#include "Plot2DTab.h"
#include "ExprPad.h"
#include "Theme.h"
#include "core/parser.hpp"
#include "utils/grid.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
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

    void setData(const std::vector<double> &xs, const std::vector<double> &ys,
                 double xmin, double xmax)
    {
        xs_ = xs;
        ys_ = ys;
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
        for (double y : ys_)
        {
            if (std::isfinite(y))
            {
                if (y < ymin)
                    ymin = y;
                if (y > ymax)
                    ymax = y;
            }
        }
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

        // Числовые подписи делений по обеим осям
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

        p.setPen(QPen(Theme::accent(), 2));
        QPainterPath path;
        bool started = false;
        for (size_t i = 0; i < xs_.size(); ++i)
        {
            if (!std::isfinite(ys_[i]))
            {
                started = false;
                continue;
            }
            if (ys_[i] < ymin - (ymax - ymin) * 0.5 ||
                ys_[i] > ymax + (ymax - ymin) * 0.5)
            {
                started = false;
                continue;
            }
            double px = toPixelX(xs_[i]);
            double py = toPixelY(ys_[i]);
            if (!started)
            {
                path.moveTo(px, py);
                started = true;
            }
            else
            {
                path.lineTo(px, py);
            }
        }
        p.drawPath(path);
    }

private:
    std::vector<double> xs_, ys_;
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

    auto *pad = new ExprPad;
    pad->setTarget(funcInput);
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

    statusLabel = new QLabel("Введите функцию и нажмите «Построить»");
    statusLabel->setStyleSheet("color: gray;");
    layout->addWidget(statusLabel);

    canvas = new PlotCanvas;
    layout->addWidget(canvas, 1);

    connect(plotBtn, &QPushButton::clicked, this, &Plot2DTab::onPlot);
    connect(funcInput, &QLineEdit::returnPressed, this, &Plot2DTab::onPlot);
}

void Plot2DTab::onPlot()
{
    QString expr = funcInput->text().trimmed();
    if (expr.isEmpty())
        return;

    double xmin = xMinBox->value();
    double xmax = xMaxBox->value();
    if (xmin >= xmax)
    {
        statusLabel->setText("Ошибка: x_min должен быть меньше x_max");
        statusLabel->setStyleSheet("color: red;");
        return;
    }

    Parser p;
    const int N = 800;
    std::vector<double> xs, ys;
    xs.reserve(N);
    ys.reserve(N);

    double step = (xmax - xmin) / (N - 1);
    int errors = 0;
    for (int i = 0; i < N; ++i)
    {
        double x = xmin + i * step;
        xs.push_back(x);
        try
        {
            p.variables["x"] = x;
            ys.push_back(p.evaluate(expr.toStdString()));
        }
        catch (...)
        {
            ys.push_back(std::nan(""));
            ++errors;
        }
    }

    canvas->setData(xs, ys, xmin, xmax);

    if (errors > 0)
    {
        statusLabel->setText(QString("Построено. Точек с ошибкой: %1 из %2").arg(errors).arg(N));
        statusLabel->setStyleSheet("color: orange;");
    }
    else
    {
        statusLabel->setText("Построено успешно");
        statusLabel->setStyleSheet("color: green;");
    }
}
