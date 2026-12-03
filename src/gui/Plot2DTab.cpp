#include "Plot2DTab.h"
#include "ExprPad.h"
#include "Theme.h"
#include "core/parser.hpp"
#include "core/numerics.hpp"
#include "utils/grid.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <vector>

class PlotCanvas : public QWidget
{
public:
    explicit PlotCanvas(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(400, 300);
        setStyleSheet(QString("background-color: %1; border: 1px solid %2; border-radius: 6px;")
                          .arg(Theme::surface().name(), Theme::border().name()));
    }

    void setData(const std::vector<double> &xs,
                 const std::vector<double> &y1,
                 const std::vector<double> &y2,
                 const std::vector<double> &deriv,
                 const std::vector<double> &rootsX,
                 const std::vector<double> &rootsY,
                 bool showArea,
                 double xmin, double xmax)
    {
        xs_ = xs;
        y1_ = y1;
        y2_ = y2;
        d1_ = deriv;
        rootsX_ = rootsX;
        rootsY_ = rootsY;
        showArea_ = showArea;
        xmin_ = xmin;
        xmax_ = xmax;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int W = width();
        const int H = height();
        const int left = 58, right = 18, top = 16, bottom = 36;

        double ymin = 1e300, ymax = -1e300;
        auto extendRange = [&](const std::vector<double> &ys)
        {
            for (double y : ys)
            {
                if (std::isfinite(y))
                {
                    if (y < ymin)
                        ymin = y;
                    if (y > ymax)
                        ymax = y;
                }
            }
        };
        extendRange(y1_);
        extendRange(y2_);
        extendRange(d1_);

        if (ymin > ymax)
        {
            ymin = -1;
            ymax = 1;
        }
        if (ymax - ymin < 1e-9)
        {
            ymin -= 1;
            ymax += 1;
        }

        auto toPixelX = [&](double x)
        {
            return left + (x - xmin_) / (xmax_ - xmin_) * (W - left - right);
        };
        auto toPixelY = [&](double y)
        {
            return H - bottom - (y - ymin) / (ymax - ymin) * (H - top - bottom);
        };

        const double xStep = niceStep(xmax_ - xmin_, 8);
        const double yStep = niceStep(ymax - ymin, 6);

        p.setPen(QPen(Theme::grid(), 1, Qt::DashLine));
        for (double x = std::ceil(xmin_ / xStep) * xStep; x <= xmax_ + xStep * 1e-6; x += xStep)
        {
            const double px = toPixelX(x);
            p.drawLine(QPointF(px, top), QPointF(px, H - bottom));
        }
        for (double y = std::ceil(ymin / yStep) * yStep; y <= ymax + yStep * 1e-6; y += yStep)
        {
            const double py = toPixelY(y);
            p.drawLine(QPointF(left, py), QPointF(W - right, py));
        }

        // Оси X и Y
        p.setPen(QPen(Theme::ink(), 1));
        if (ymin <= 0 && ymax >= 0)
            p.drawLine(QPointF(left, toPixelY(0)), QPointF(W - right, toPixelY(0)));
        if (xmin_ <= 0 && xmax_ >= 0)
            p.drawLine(QPointF(toPixelX(0), top), QPointF(toPixelX(0), H - bottom));

        p.setPen(Theme::ink());
        const QFontMetrics fm(p.font());
        for (double x = std::ceil(xmin_ / xStep) * xStep; x <= xmax_ + xStep * 1e-6; x += xStep)
        {
            const QString s = formatTick(x, xStep);
            const double px = toPixelX(x);
            p.drawText(QPointF(px - fm.horizontalAdvance(s) / 2.0, H - bottom + fm.ascent() + 6), s);
        }
        for (double y = std::ceil(ymin / yStep) * yStep; y <= ymax + yStep * 1e-6; y += yStep)
        {
            const QString s = formatTick(y, yStep);
            const double py = toPixelY(y);
            p.drawText(QPointF(left - 8 - fm.horizontalAdvance(s), py + fm.ascent() / 3.0), s);
        }

        const QRectF plotRect(left, top, W - left - right, H - top - bottom);

        if (showArea_ && !y1_.empty())
        {
            p.save();
            p.setClipRect(plotRect);
            QPainterPath area;
            bool started = false;
            double lastX = 0.0;
            for (size_t i = 0; i < xs_.size(); ++i)
            {
                if (!std::isfinite(y1_[i]))
                {
                    if (started)
                    {
                        area.lineTo(lastX, toPixelY(0.0));
                        area.closeSubpath();
                        started = false;
                    }
                    continue;
                }
                const double px = toPixelX(xs_[i]);
                const double py = toPixelY(y1_[i]);
                if (!started)
                {
                    area.moveTo(px, toPixelY(0.0));
                    area.lineTo(px, py);
                    started = true;
                }
                else
                {
                    area.lineTo(px, py);
                }
                lastX = px;
            }
            if (started)
            {
                area.lineTo(lastX, toPixelY(0.0));
                area.closeSubpath();
            }
            p.fillPath(area, QColor(63, 95, 143, 45));
            p.restore();
        }

        auto drawCurve = [&](const std::vector<double> &ys, const QPen &pen)
        {
            p.setPen(pen);
            QPainterPath path;
            bool started = false;
            for (size_t i = 0; i < xs_.size() && i < ys.size(); ++i)
            {
                const double yv = ys[i];
                if (!std::isfinite(yv) ||
                    yv < ymin - (ymax - ymin) * 0.5 ||
                    yv > ymax + (ymax - ymin) * 0.5)
                {
                    started = false;
                    continue;
                }
                const QPointF pt(toPixelX(xs_[i]), toPixelY(yv));
                if (!started)
                {
                    path.moveTo(pt);
                    started = true;
                }
                else
                {
                    path.lineTo(pt);
                }
            }
            p.drawPath(path);
        };

        if (!d1_.empty())
            drawCurve(d1_, QPen(QColor(0x7a, 0x6f, 0x5c), 1.5, Qt::DashLine));
        drawCurve(y1_, QPen(Theme::accent(), 2));
        if (!y2_.empty())
            drawCurve(y2_, QPen(Theme::marginRed(), 2));

        for (size_t i = 0; i < rootsX_.size() && i < rootsY_.size(); ++i)
        {
            if (!std::isfinite(rootsX_[i]) || !std::isfinite(rootsY_[i]))
                continue;
            const QPointF pt(toPixelX(rootsX_[i]), toPixelY(rootsY_[i]));
            if (!plotRect.adjusted(-2, -2, 2, 2).contains(pt))
                continue;
            p.setPen(QPen(Theme::marginRed(), 2));
            p.setBrush(Theme::surface());
            p.drawEllipse(pt, 4.5, 4.5);
        }
    }

private:
    std::vector<double> xs_, y1_, y2_, d1_, rootsX_, rootsY_;
    bool showArea_ = false;
    double xmin_ = -10, xmax_ = 10;
};

Plot2DTab::Plot2DTab(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    auto *funcRow = new QHBoxLayout;
    funcRow->addWidget(new QLabel("y ="));
    funcInput = new QLineEdit("sin(x)");
    funcInput->setFont(QFont("Monospace", 12));
    funcInput->setPlaceholderText("функция от x, например sin(x) + x^2/10");
    funcRow->addWidget(funcInput);
    layout->addLayout(funcRow);

    auto *funcRow2 = new QHBoxLayout;
    funcRow2->addWidget(new QLabel("y₂ ="));
    func2Input = new QLineEdit;
    func2Input->setFont(QFont("Monospace", 12));
    func2Input->setPlaceholderText("необязательно: вторая функция для поиска пересечений");
    funcRow2->addWidget(func2Input);
    layout->addLayout(funcRow2);

    auto *pad = new ExprPad;
    pad->setTarget(funcInput);
    pad->addTarget(func2Input);
    pad->configureButtons(56, 36, 12);
    pad->addRow({"x", "(", ")", "+", "-", "*", "/", "^", "!"},
                {"Переменная x — аргумент функции",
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
    xMinBox->setValue(-10);
    xMinBox->setDecimals(2);
    rangeRow->addWidget(xMinBox);

    rangeRow->addWidget(new QLabel("до"));
    xMaxBox = new QDoubleSpinBox;
    xMaxBox->setRange(-1000, 1000);
    xMaxBox->setValue(10);
    xMaxBox->setDecimals(2);
    rangeRow->addWidget(xMaxBox);

    plotBtn = new QPushButton("Построить");
    rangeRow->addWidget(plotBtn);
    rangeRow->addStretch();
    layout->addLayout(rangeRow);

    auto *optionsRow = new QHBoxLayout;
    derivBox = new QCheckBox("Производная y₁");
    derivBox->setToolTip("Показать численную производную первой функции");
    areaBox = new QCheckBox("Площадь под y₁");
    areaBox->setToolTip("Залить область и показать определённый интеграл на [x_min, x_max]");
    optionsRow->addWidget(derivBox);
    optionsRow->addWidget(areaBox);
    optionsRow->addStretch();
    layout->addLayout(optionsRow);

    statusLabel = new QLabel("Введите функцию и нажмите «Построить»");
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("color: gray;");
    layout->addWidget(statusLabel);

    canvas = new PlotCanvas;
    layout->addWidget(canvas, 1);

    connect(plotBtn, &QPushButton::clicked, this, &Plot2DTab::onPlot);
    connect(funcInput, &QLineEdit::returnPressed, this, &Plot2DTab::onPlot);
    connect(func2Input, &QLineEdit::returnPressed, this, &Plot2DTab::onPlot);
    connect(derivBox, &QCheckBox::toggled, this, &Plot2DTab::onPlot);
    connect(areaBox, &QCheckBox::toggled, this, &Plot2DTab::onPlot);
}

void Plot2DTab::onPlot()
{
    const QString expr1 = funcInput->text().trimmed();
    if (expr1.isEmpty())
        return;
    const QString expr2 = func2Input->text().trimmed();

    const double xmin = xMinBox->value();
    const double xmax = xMaxBox->value();
    if (xmin >= xmax)
    {
        statusLabel->setText("Ошибка: x_min должен быть меньше x_max");
        statusLabel->setStyleSheet("color: red;");
        return;
    }

    const std::string e1 = expr1.toStdString();
    const std::string e2 = expr2.toStdString();

    Parser p;
    const int N = 800;
    const double step = (xmax - xmin) / (N - 1);

    std::vector<double> xs(N), y1(N);
    std::vector<double> y2;
    if (!expr2.isEmpty())
        y2.resize(N);
    int errors = 0;

    for (int i = 0; i < N; ++i)
    {
        const double x = xmin + i * step;
        xs[i] = x;
        try
        {
            p.variables["x"] = x;
            y1[i] = p.evaluate(e1);
        }
        catch (...)
        {
            y1[i] = std::nan("");
            ++errors;
        }
        if (!expr2.isEmpty())
        {
            try
            {
                p.variables["x"] = x;
                y2[i] = p.evaluate(e2);
            }
            catch (...)
            {
                y2[i] = std::nan("");
                ++errors;
            }
        }
    }

    std::vector<double> deriv;
    if (derivBox->isChecked())
    {
        deriv.reserve(N);
        for (int i = 0; i < N; ++i)
        {
            try
            {
                deriv.push_back(num::derivative(e1, xs[i]));
            }
            catch (...)
            {
                deriv.push_back(std::nan(""));
            }
        }
    }

    std::vector<double> rootsX, rootsY;
    if (!expr2.isEmpty())
    {
        try
        {
            rootsX = num::solve("(" + e1 + ") - (" + e2 + ")", xmin, xmax);
            for (double rx : rootsX)
            {
                double ry = std::nan("");
                try
                {
                    ry = num::evalAt(e1, rx);
                }
                catch (...)
                {
                }
                rootsY.push_back(ry);
            }
        }
        catch (...)
        {
            rootsX.clear();
            rootsY.clear();
        }
    }

    double area = std::nan("");
    if (areaBox->isChecked())
    {
        try
        {
            area = num::integral(e1, xmin, xmax);
        }
        catch (...)
        {
            area = std::nan("");
        }
    }

    canvas->setData(xs, y1, y2, deriv, rootsX, rootsY, areaBox->isChecked(), xmin, xmax);

    auto fmt = [](double v)
    { return QString::number(v, 'g', 6); };
    QStringList parts;
    parts << QString("Построено по %1 точкам").arg(N);
    if (errors > 0)
        parts << QString("точек с ошибкой: %1").arg(errors);

    if (!expr2.isEmpty())
    {
        if (rootsX.empty())
        {
            parts << "пересечений не найдено";
        }
        else
        {
            QStringList list;
            const int shown = std::min<int>(int(rootsX.size()), 5);
            for (int i = 0; i < shown; ++i)
                list << fmt(rootsX[i]);
            QString s = QString("пересечения по x: %1").arg(list.join(", "));
            if (int(rootsX.size()) > shown)
                s += ", …";
            parts << s;
        }
    }

    if (areaBox->isChecked())
        parts << (std::isfinite(area) ? QString("площадь ≈ %1").arg(fmt(area))
                                      : QString("площадь: не вычислена"));

    statusLabel->setText(parts.join("; "));

    if (errors == N * (expr2.isEmpty() ? 1 : 2))
        statusLabel->setStyleSheet("color: red;");
    else if (errors > 0 || (areaBox->isChecked() && !std::isfinite(area)))
        statusLabel->setStyleSheet("color: orange;");
    else
        statusLabel->setStyleSheet("color: green;");
}
