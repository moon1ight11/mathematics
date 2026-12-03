#include "Plot3DTab.h"
#include "ExprPad.h"
#include "Theme.h"
#include "core/parser.hpp"
#include "core/numerics.hpp"

#include <QColor>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QPainter>
#include <QVBoxLayout>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLWidget>
#include <QVector3D>
#include <QVector4D>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace
{

    const char *kSurfaceVert = R"(#version 120
uniform mat4 uMvp;
uniform mat3 uNormalMatrix;
attribute vec3 aPos;
attribute vec3 aNormal;
varying vec3 vNormal;
varying float vHeight;
void main()
{
    gl_Position = uMvp * vec4(aPos, 1.0);
    vNormal = uNormalMatrix * aNormal;
    vHeight = clamp(aPos.y, -1.0, 1.0);
}
)";

    const char *kSurfaceFrag = R"(#version 120
varying vec3 vNormal;
varying float vHeight;
uniform vec3 uLightDir;
void main()
{
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing)
        n = -n;

    float diff = max(dot(n, normalize(uLightDir)), 0.0);

    float t = vHeight * 0.5 + 0.5;
    vec3 low  = vec3(0.18, 0.33, 0.85);
    vec3 mid  = vec3(0.30, 0.80, 0.45);
    vec3 high = vec3(0.95, 0.80, 0.20);
    vec3 base = mix(low, mid, smoothstep(0.0, 0.5, t));
    base = mix(base, high, smoothstep(0.5, 1.0, t));

    gl_FragColor = vec4(base * (0.38 + 0.70 * diff), 1.0);
}
)";

    const char *kLineVert = R"(#version 120
uniform mat4 uMvp;
attribute vec3 aPos;
void main() { gl_Position = uMvp * vec4(aPos, 1.0); }
)";

    const char *kLineFrag = R"(#version 120
uniform vec4 uColor;
void main() { gl_FragColor = uColor; }
)";

    void pushPoint(std::vector<float> &out, const QVector3D &p)
    {
        out.push_back(p.x());
        out.push_back(p.y());
        out.push_back(p.z());
    }

} // namespace

class SurfaceView : public QOpenGLWidget, protected QOpenGLFunctions
{
public:
    explicit SurfaceView(QWidget *parent = nullptr);
    ~SurfaceView() override;

    // z хранится построчно: z[j * nx + i] — значение в узле (i, j).
    void setData(const std::vector<double> &z, int nx, int ny,
                 double xmin, double xmax, double ymin, double ymax);
    void setGridVisible(bool on);

protected:
    void initializeGL() override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;

private:
    void uploadIfNeeded();
    void drawRangeOverlay(QPainter &painter);

    QOpenGLShaderProgram surfaceProgram_;
    QOpenGLShaderProgram lineProgram_;
    QOpenGLBuffer surfaceVbo_{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer wireVbo_{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer frameVbo_{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer axisVbo_{QOpenGLBuffer::VertexBuffer};

    std::vector<float> surfaceVerts_;
    std::vector<float> wireVerts_;
    std::vector<float> frameVerts_;
    std::vector<float> axisVerts_;

    int surfaceCount_ = 0;
    int wireCount_ = 0;
    int frameCount_ = 0;
    int axisCount_ = 0;

    bool dirty_ = false;
    bool gridVisible_ = true;

    double rangeX_[2] = {-1.0, 1.0};
    double rangeY_[2] = {-1.0, 1.0};
    double rangeZ_[2] = {-1.0, 1.0};

    float yaw_ = -35.0f;
    float pitch_ = 25.0f;
    float distance_ = 3.2f;
    QPoint lastMouse_;
    bool rotating_ = false;
};

SurfaceView::SurfaceView(QWidget *parent) : QOpenGLWidget(parent)
{
    setMinimumSize(420, 320);
    setFocusPolicy(Qt::StrongFocus);
}

SurfaceView::~SurfaceView()
{
    if (!isValid())
        return;

    makeCurrent();
    surfaceVbo_.destroy();
    wireVbo_.destroy();
    frameVbo_.destroy();
    axisVbo_.destroy();
    surfaceProgram_.removeAllShaders();
    lineProgram_.removeAllShaders();
    doneCurrent();
}

void SurfaceView::setGridVisible(bool on)
{
    gridVisible_ = on;
    update();
}

void SurfaceView::initializeGL()
{
    initializeOpenGLFunctions();

    const QColor bg = Theme::paper();
    glClearColor(float(bg.redF()), float(bg.greenF()), float(bg.blueF()), 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    surfaceProgram_.addShaderFromSourceCode(QOpenGLShader::Vertex, kSurfaceVert);
    surfaceProgram_.addShaderFromSourceCode(QOpenGLShader::Fragment, kSurfaceFrag);
    surfaceProgram_.bindAttributeLocation("aPos", 0);
    surfaceProgram_.bindAttributeLocation("aNormal", 1);
    if (!surfaceProgram_.link())
        qWarning("3D: surface shaders failed: %s", qPrintable(surfaceProgram_.log()));

    lineProgram_.addShaderFromSourceCode(QOpenGLShader::Vertex, kLineVert);
    lineProgram_.addShaderFromSourceCode(QOpenGLShader::Fragment, kLineFrag);
    lineProgram_.bindAttributeLocation("aPos", 0);
    if (!lineProgram_.link())
        qWarning("3D: line shaders failed: %s", qPrintable(lineProgram_.log()));

    surfaceVbo_.create();
    wireVbo_.create();
    frameVbo_.create();
    axisVbo_.create();
}

void SurfaceView::uploadIfNeeded()
{
    if (!dirty_)
        return;
    dirty_ = false;

    auto upload = [](QOpenGLBuffer &buf, const std::vector<float> &data)
    {
        if (data.empty())
            return;
        buf.bind();
        buf.allocate(data.data(), int(data.size() * sizeof(float)));
        buf.release();
    };

    upload(surfaceVbo_, surfaceVerts_);
    upload(wireVbo_, wireVerts_);
    upload(frameVbo_, frameVerts_);
    upload(axisVbo_, axisVerts_);

    surfaceCount_ = int(surfaceVerts_.size() / 6);
    wireCount_ = int(wireVerts_.size() / 3);
    frameCount_ = int(frameVerts_.size() / 3);
    axisCount_ = int(axisVerts_.size() / 3);
}

void SurfaceView::setData(const std::vector<double> &z, int nx, int ny,
                          double xmin, double xmax, double ymin, double ymax)
{
    rangeX_[0] = xmin;
    rangeX_[1] = xmax;
    rangeY_[0] = ymin;
    rangeY_[1] = ymax;

    surfaceVerts_.clear();
    wireVerts_.clear();
    frameVerts_.clear();
    axisVerts_.clear();
    surfaceCount_ = wireCount_ = frameCount_ = axisCount_ = 0;

    if (nx < 2 || ny < 2 || int(z.size()) != nx * ny)
    {
        dirty_ = true;
        update();
        return;
    }

    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : z)
    {
        if (std::isfinite(v))
        {
            zmin = std::min(zmin, v);
            zmax = std::max(zmax, v);
        }
    }
    const bool hasData = (zmin <= zmax);
    if (!hasData)
    {
        zmin = -1.0;
        zmax = 1.0;
    }

    rangeZ_[0] = hasData ? zmin : 0.0;
    rangeZ_[1] = hasData ? zmax : 0.0;

    if (zmax - zmin < 1e-12)
    {
        zmin -= 0.5;
        zmax += 0.5;
    }

    const double zspan = zmax - zmin;

    std::vector<QVector3D> pos(size_t(nx) * ny);
    std::vector<QVector3D> normals(size_t(nx) * ny, QVector3D(0.0f, 0.0f, 0.0f));
    std::vector<bool> valid(size_t(nx) * ny, false);

    for (int j = 0; j < ny; ++j)
    {
        for (int i = 0; i < nx; ++i)
        {
            const int idx = j * nx + i;
            const double zv = z[idx];
            if (!std::isfinite(zv))
                continue;

            const double u = 2.0 * i / (nx - 1) - 1.0;
            const double v = 2.0 * j / (ny - 1) - 1.0;
            const double h = 2.0 * (zv - zmin) / zspan - 1.0;

            pos[idx] = QVector3D(float(u), float(h), float(v));
            valid[idx] = true;
        }
    }

    for (int j = 0; j < ny - 1; ++j)
    {
        for (int i = 0; i < nx - 1; ++i)
        {
            const int i00 = j * nx + i;
            const int i10 = i00 + 1;
            const int i01 = i00 + nx;
            const int i11 = i01 + 1;
            if (!(valid[i00] && valid[i10] && valid[i01] && valid[i11]))
                continue;

            const QVector3D a = pos[i00];
            const QVector3D b = pos[i10];
            const QVector3D c = pos[i11];
            const QVector3D d = pos[i01];

            const QVector3D n1 = QVector3D::crossProduct(b - a, c - a);
            const QVector3D n2 = QVector3D::crossProduct(c - a, d - a);

            normals[i00] += n1;
            normals[i10] += n1;
            normals[i11] += n1;
            normals[i00] += n2;
            normals[i11] += n2;
            normals[i01] += n2;
        }
    }

    auto emitVertex = [&](int idx)
    {
        const QVector3D &p = pos[idx];
        QVector3D n = normals[idx];
        if (n.lengthSquared() < 1e-20f)
            n = QVector3D(0.0f, 1.0f, 0.0f);
        else
            n.normalize();
        surfaceVerts_.insert(surfaceVerts_.end(), {p.x(), p.y(), p.z(), n.x(), n.y(), n.z()});
    };

    for (int j = 0; j < ny - 1; ++j)
    {
        for (int i = 0; i < nx - 1; ++i)
        {
            const int i00 = j * nx + i;
            const int i10 = i00 + 1;
            const int i01 = i00 + nx;
            const int i11 = i01 + 1;
            if (!(valid[i00] && valid[i10] && valid[i01] && valid[i11]))
                continue;

            emitVertex(i00);
            emitVertex(i10);
            emitVertex(i11);
            emitVertex(i00);
            emitVertex(i11);
            emitVertex(i01);
        }
    }

    const int stepX = std::max(1, (nx - 1) / 16);
    const int stepY = std::max(1, (ny - 1) / 16);

    for (int j = 0; j < ny; j += stepY)
    {
        for (int i = 0; i < nx - 1; ++i)
        {
            const int a = j * nx + i;
            if (valid[a] && valid[a + 1])
            {
                pushPoint(wireVerts_, pos[a]);
                pushPoint(wireVerts_, pos[a + 1]);
            }
        }
    }
    if ((ny - 1) % stepY != 0)
    {
        const int j = ny - 1;
        for (int i = 0; i < nx - 1; ++i)
        {
            const int a = j * nx + i;
            if (valid[a] && valid[a + 1])
            {
                pushPoint(wireVerts_, pos[a]);
                pushPoint(wireVerts_, pos[a + 1]);
            }
        }
    }
    for (int i = 0; i < nx; i += stepX)
    {
        for (int j = 0; j < ny - 1; ++j)
        {
            const int a = j * nx + i;
            if (valid[a] && valid[a + nx])
            {
                pushPoint(wireVerts_, pos[a]);
                pushPoint(wireVerts_, pos[a + nx]);
            }
        }
    }
    if ((nx - 1) % stepX != 0)
    {
        const int i = nx - 1;
        for (int j = 0; j < ny - 1; ++j)
        {
            const int a = j * nx + i;
            if (valid[a] && valid[a + nx])
            {
                pushPoint(wireVerts_, pos[a]);
                pushPoint(wireVerts_, pos[a + nx]);
            }
        }
    }

    const float corners[8][3] = {
        {-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, -1}, {1, 1, 1}, {-1, 1, 1}};
    const int edges[12][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (const auto &e : edges)
    {
        pushPoint(frameVerts_, QVector3D(corners[e[0]][0], corners[e[0]][1], corners[e[0]][2]));
        pushPoint(frameVerts_, QVector3D(corners[e[1]][0], corners[e[1]][1], corners[e[1]][2]));
    }

    axisVerts_.clear();
    const QVector3D origin(-1.0f, -1.0f, -1.0f);
    pushPoint(axisVerts_, origin);
    pushPoint(axisVerts_, QVector3D(1.0f, -1.0f, -1.0f)); // X
    pushPoint(axisVerts_, origin);
    pushPoint(axisVerts_, QVector3D(-1.0f, 1.0f, -1.0f)); // Y (высота)
    pushPoint(axisVerts_, origin);
    pushPoint(axisVerts_, QVector3D(-1.0f, -1.0f, 1.0f)); // Z (глубина)

    dirty_ = true;
    update();
}

void SurfaceView::paintGL()
{
    QPainter painter(this);
    painter.beginNativePainting();

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    uploadIfNeeded();

    const float aspect = height() > 0 ? float(width()) / float(height()) : 1.0f;

    QMatrix4x4 projection;
    projection.perspective(45.0f, aspect, 0.1f, 100.0f);

    QMatrix4x4 view;
    view.translate(0.0f, 0.0f, -distance_);
    view.rotate(pitch_, 1.0f, 0.0f, 0.0f);
    view.rotate(yaw_, 0.0f, 1.0f, 0.0f);

    const QMatrix4x4 mvp = projection * view;

    if (surfaceCount_ > 0)
    {
        surfaceProgram_.bind();
        surfaceProgram_.setUniformValue("uMvp", mvp);
        surfaceProgram_.setUniformValue("uNormalMatrix", view.normalMatrix());
        surfaceProgram_.setUniformValue("uLightDir", QVector3D(0.45f, 0.85f, 0.55f));

        surfaceVbo_.bind();
        surfaceProgram_.enableAttributeArray(0);
        surfaceProgram_.enableAttributeArray(1);
        surfaceProgram_.setAttributeBuffer(0, GL_FLOAT, 0, 3, 6 * sizeof(float));
        surfaceProgram_.setAttributeBuffer(1, GL_FLOAT, 3 * sizeof(float), 3, 6 * sizeof(float));

        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
        glDrawArrays(GL_TRIANGLES, 0, surfaceCount_);
        glDisable(GL_POLYGON_OFFSET_FILL);

        surfaceProgram_.disableAttributeArray(0);
        surfaceProgram_.disableAttributeArray(1);
        surfaceVbo_.release();
        surfaceProgram_.release();
    }

    lineProgram_.bind();
    lineProgram_.setUniformValue("uMvp", mvp);

    glLineWidth(1.0f);

    if (gridVisible_ && wireCount_ > 0)
    {
        const QColor wire = Theme::ink();
        lineProgram_.setUniformValue("uColor", QVector4D(float(wire.redF()), float(wire.greenF()),
                                                         float(wire.blueF()), 1.0f));
        wireVbo_.bind();
        lineProgram_.enableAttributeArray(0);
        lineProgram_.setAttributeBuffer(0, GL_FLOAT, 0, 3, 3 * sizeof(float));
        glDrawArrays(GL_LINES, 0, wireCount_);
        lineProgram_.disableAttributeArray(0);
        wireVbo_.release();
    }

    if (frameCount_ > 0)
    {
        lineProgram_.setUniformValue("uColor", QVector4D(0.55f, 0.52f, 0.45f, 1.0f));
        frameVbo_.bind();
        lineProgram_.enableAttributeArray(0);
        lineProgram_.setAttributeBuffer(0, GL_FLOAT, 0, 3, 3 * sizeof(float));
        glDrawArrays(GL_LINES, 0, frameCount_);
        lineProgram_.disableAttributeArray(0);
        frameVbo_.release();
    }

    if (axisCount_ >= 6)
    {
        axisVbo_.bind();
        lineProgram_.enableAttributeArray(0);
        lineProgram_.setAttributeBuffer(0, GL_FLOAT, 0, 3, 3 * sizeof(float));

        glLineWidth(2.0f);
        const QVector4D colors[3] = {
            QVector4D(0.85f, 0.20f, 0.20f, 1.0f),
            QVector4D(0.15f, 0.65f, 0.20f, 1.0f),
            QVector4D(0.20f, 0.35f, 0.90f, 1.0f)};
        for (int k = 0; k < 3; ++k)
        {
            lineProgram_.setUniformValue("uColor", colors[k]);
            glDrawArrays(GL_LINES, k * 2, 2);
        }
        glLineWidth(1.0f);

        lineProgram_.disableAttributeArray(0);
        axisVbo_.release();
    }

    lineProgram_.release();

    painter.endNativePainting();
    drawRangeOverlay(painter);
}

void SurfaceView::drawRangeOverlay(QPainter &painter)
{
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QFont font = painter.font();
    font.setBold(true);
    font.setPointSizeF(std::max(8.0, font.pointSizeF()));
    painter.setFont(font);
    const QFontMetrics fm(font);

    auto fmt = [](double v)
    {
        return QString::number(v, 'g', 4);
    };

    struct Row
    {
        QColor color;
        QString text;
    };
    const Row rows[3] = {
        {QColor(0x85, 0x20, 0x20), QStringLiteral("X: %1 … %2").arg(fmt(rangeX_[0]), fmt(rangeX_[1]))},
        {QColor(0x15, 0x65, 0x20), QStringLiteral("Y (высота): %1 … %2").arg(fmt(rangeY_[0]), fmt(rangeY_[1]))},
        {QColor(0x20, 0x35, 0x90), QStringLiteral("Z: %1 … %2").arg(fmt(rangeZ_[0]), fmt(rangeZ_[1]))}};

    int textWidth = 0;
    for (const Row &row : rows)
        textWidth = std::max(textWidth, fm.horizontalAdvance(row.text));

    const int margin = 10;
    const int lineH = fm.height() + 1;
    const QRectF bg(margin - 6, height() - margin - lineH * 3 - 8,
                    textWidth + 14, lineH * 3 + 10);

    painter.setPen(QPen(Theme::border(), 1));
    painter.setBrush(QColor(255, 253, 247, 215));
    painter.drawRoundedRect(bg, 6, 6);

    int y = int(bg.top()) + 5;
    for (const Row &row : rows)
    {
        painter.setPen(row.color);
        painter.drawText(QPointF(bg.left() + 8, y + fm.ascent()), row.text);
        y += lineH;
    }
}

void SurfaceView::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton)
    {
        rotating_ = true;
        lastMouse_ = e->pos();
        e->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(e);
}

void SurfaceView::mouseMoveEvent(QMouseEvent *e)
{
    if (!rotating_)
    {
        QOpenGLWidget::mouseMoveEvent(e);
        return;
    }

    const QPoint delta = e->pos() - lastMouse_;
    lastMouse_ = e->pos();

    yaw_ += delta.x() * 0.6f;
    pitch_ += delta.y() * 0.6f;
    pitch_ = std::clamp(pitch_, -89.0f, 89.0f);

    update();
    e->accept();
}

void SurfaceView::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton)
    {
        rotating_ = false;
        e->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(e);
}

void SurfaceView::mouseDoubleClickEvent(QMouseEvent *e)
{
    yaw_ = -35.0f;
    pitch_ = 25.0f;
    distance_ = 3.2f;
    update();
    e->accept();
}

void SurfaceView::wheelEvent(QWheelEvent *e)
{
    distance_ *= std::pow(1.0015f, -float(e->angleDelta().y()));
    distance_ = std::clamp(distance_, 1.2f, 20.0f);
    update();
    e->accept();
}

Plot3DTab::Plot3DTab(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    auto *funcRow = new QHBoxLayout;
    funcRow->addWidget(new QLabel("z ="));
    funcInput = new QLineEdit("sin(x)*cos(y)");
    funcInput->setFont(QFont("Monospace", 12));
    funcInput->setPlaceholderText("функция от x и y, например sin(x)*cos(y)");
    funcRow->addWidget(funcInput);
    layout->addLayout(funcRow);

    auto *pad = new ExprPad;
    pad->setTarget(funcInput);
    pad->configureButtons(56, 36, 12);
    pad->addRow({"x", "y", "(", ")", "+", "-", "*", "/", "^", "!"},
                {"Переменная x",
                 "Переменная y",
                 "Открывающая скобка",
                 "Закрывающая скобка",
                 "Сложение: a + b",
                 "Вычитание: a − b",
                 "Умножение: a * b",
                 "Деление: a / b",
                 "Степень: a ^ b",
                 "Факториал: только целые от 0 до 170"});
    pad->addRow({"sin(", "cos(", "tan(", "sqrt(", "abs(", "ln(", "log(", "exp("},
                {"Синус: sin(x)",
                 "Косинус: cos(x)",
                 "Тангенс: tan(x)",
                 "Корень: sqrt(x), x ≥ 0",
                 "Модуль: abs(x)",
                 "Натуральный логарифм: ln(x), x > 0",
                 "Логарифм: log(x) или log(a, b)",
                 "Экспонента: exp(x) = e^x"});
    pad->addRow({"pi", "e", "pow(", "min(", "max(", "⌫", "C"},
                {"Константа π ≈ 3.14159",
                 "Константа e ≈ 2.71828",
                 "Степень: pow(a, b) = a^b",
                 "Минимум: min(a, b)",
                 "Максимум: max(a, b)",
                 "Удалить символ слева от курсора",
                 "Очистить поле ввода"});
    layout->addWidget(pad);

    auto *hint = new QLabel(Theme::syntaxHint());
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #8a8375;");
    layout->addWidget(hint);

    auto *rangeRow = new QHBoxLayout;
    rangeRow->addWidget(new QLabel("x от"));
    xMinBox = new QDoubleSpinBox;
    xMinBox->setRange(-1000, 1000);
    xMinBox->setValue(-5);
    xMinBox->setDecimals(2);
    rangeRow->addWidget(xMinBox);

    rangeRow->addWidget(new QLabel("до"));
    xMaxBox = new QDoubleSpinBox;
    xMaxBox->setRange(-1000, 1000);
    xMaxBox->setValue(5);
    xMaxBox->setDecimals(2);
    rangeRow->addWidget(xMaxBox);

    rangeRow->addWidget(new QLabel("y от"));
    yMinBox = new QDoubleSpinBox;
    yMinBox->setRange(-1000, 1000);
    yMinBox->setValue(-5);
    yMinBox->setDecimals(2);
    rangeRow->addWidget(yMinBox);

    rangeRow->addWidget(new QLabel("до"));
    yMaxBox = new QDoubleSpinBox;
    yMaxBox->setRange(-1000, 1000);
    yMaxBox->setValue(5);
    yMaxBox->setDecimals(2);
    rangeRow->addWidget(yMaxBox);

    rangeRow->addWidget(new QLabel("точек"));
    resBox = new QSpinBox;
    resBox->setRange(10, 250);
    resBox->setValue(70);
    rangeRow->addWidget(resBox);

    gridBox = new QCheckBox("Сетка");
    gridBox->setChecked(true);
    rangeRow->addWidget(gridBox);

    plotBtn = new QPushButton("Построить");
    rangeRow->addWidget(plotBtn);
    rangeRow->addStretch();
    layout->addLayout(rangeRow);

    statusLabel = new QLabel("Введите z = f(x, y) и нажмите «Построить». "
                             "ЛКМ — вращение, колесо — масштаб, двойной клик — сброс.");
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("color: gray;");
    layout->addWidget(statusLabel);

    view = new SurfaceView;
    layout->addWidget(view, 1);

    connect(plotBtn, &QPushButton::clicked, this, &Plot3DTab::onPlot);
    connect(funcInput, &QLineEdit::returnPressed, this, &Plot3DTab::onPlot);
    connect(gridBox, &QCheckBox::toggled, this, &Plot3DTab::onGridToggled);
}

void Plot3DTab::onGridToggled(bool on)
{
    view->setGridVisible(on);
}

void Plot3DTab::onPlot()
{
    const QString expr = funcInput->text().trimmed();
    if (expr.isEmpty())
        return;

    const double xmin = xMinBox->value();
    const double xmax = xMaxBox->value();
    const double ymin = yMinBox->value();
    const double ymax = yMaxBox->value();

    if (xmin >= xmax || ymin >= ymax)
    {
        statusLabel->setText("Ошибка: минимум диапазона должен быть меньше максимума");
        statusLabel->setStyleSheet("color: red;");
        return;
    }

    const int N = resBox->value();
    std::vector<double> z(size_t(N) * N);

    Parser p;
    int errors = 0;

    const double dx = (xmax - xmin) / (N - 1);
    const double dy = (ymax - ymin) / (N - 1);

    for (int j = 0; j < N; ++j)
    {
        const double y = ymin + j * dy;
        for (int i = 0; i < N; ++i)
        {
            const double x = xmin + i * dx;
            try
            {
                p.variables["x"] = x;
                p.variables["y"] = y;
                z[size_t(j) * N + i] = p.evaluate(expr.toStdString());
            }
            catch (...)
            {
                z[size_t(j) * N + i] = std::nan("");
                ++errors;
            }
        }
    }

    view->setData(z, N, N, xmin, xmax, ymin, ymax);

    const double volume = num::volume(z, N, N, dx, dy);

    double dfdx = std::nan("");
    double dfdy = std::nan("");
    if (N >= 3)
    {
        const int ci = N / 2;
        const int cj = N / 2;
        const double zl = z[size_t(cj) * N + ci - 1];
        const double zr = z[size_t(cj) * N + ci + 1];
        const double zd = z[size_t(cj - 1) * N + ci];
        const double zu = z[size_t(cj + 1) * N + ci];
        if (std::isfinite(zl) && std::isfinite(zr))
            dfdx = (zr - zl) / (2.0 * dx);
        if (std::isfinite(zd) && std::isfinite(zu))
            dfdy = (zu - zd) / (2.0 * dy);
    }

    auto fmt = [](double v)
    {
        return std::isfinite(v) ? QString::number(v, 'g', 5) : QString("—");
    };

    QString info = QString("Построено: %1 × %2 точек").arg(N).arg(N);
    info += QString("\nОбъём под поверхностью ≈ %1").arg(fmt(volume));
    info += QString("\n∂f/∂x ≈ %1, ∂f/∂y ≈ %2 (в центре области)")
                .arg(fmt(dfdx), fmt(dfdy));

    const int total = N * N;
    if (errors == total)
    {
        statusLabel->setText("Ошибка: функция не вычисляется ни в одной точке");
        statusLabel->setStyleSheet("color: red;");
    }
    else if (errors > 0)
    {
        statusLabel->setText(info + QString("\nТочек с ошибкой: %1 из %2").arg(errors).arg(total));
        statusLabel->setStyleSheet("color: orange;");
    }
    else
    {
        statusLabel->setText(info);
        statusLabel->setStyleSheet("color: green;");
    }
}
