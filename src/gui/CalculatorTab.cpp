#include "CalculatorTab.h"
#include "ExprPad.h"
#include "Theme.h"
#include "core/parser.hpp"
#include "core/numerics.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>
#include <QGroupBox>
#include <QSizePolicy>
#include <QString>
#include <algorithm>

CalculatorTab::CalculatorTab(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    input = new QLineEdit;
    input->setPlaceholderText("Введите выражение: 2 + 3 * 4   или   sin(pi/2) + 2^10");
    input->setFont(QFont("Monospace", 16));
    input->setMinimumHeight(64);
    input->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(input, 1);

    auto *pad = new ExprPad;
    pad->setTarget(input);
    pad->configureButtons(64, 44, 13);

    pad->addRow({"+", "-", "*", "/", "^", "!"},
                {"Сложение: a + b",
                 "Вычитание: a − b",
                 "Умножение: a * b",
                 "Деление: a / b. Деление на ноль — ошибка",
                 "Степень: a ^ b (a в степени b)",
                 "Факториал: 5! = 120. Только целые от 0 до 170"});
    pad->addRow({"(", ")", "pi", "e"},
                {"Открывающая скобка",
                 "Закрывающая скобка",
                 "Константа π ≈ 3.14159",
                 "Константа e ≈ 2.71828"});
    pad->addRow({"sin(", "cos(", "tan(", "sqrt("},
                {"Синус угла в радианах: sin(x)",
                 "Косинус угла в радианах: cos(x)",
                 "Тангенс угла в радианах: tan(x)",
                 "Квадратный корень: sqrt(x). Из отрицательного — ошибка"});
    pad->addRow({"abs(", "exp(", "ln(", "log("},
                {"Модуль числа: abs(x)",
                 "Экспонента: exp(x) = e^x",
                 "Натуральный логарифм: ln(x), x > 0",
                 "log(x) — натуральный, log(a, b) — логарифм a по основанию b"});
    pad->addRow({"pow(", "min(", "max(", ","},
                {"Степень с двумя аргументами: pow(a, b) = a^b",
                 "Минимум двух чисел: min(a, b)",
                 "Максимум двух чисел: max(a, b)",
                 "Разделитель аргументов в pow / min / max / log"});
    pad->addRow({"C", "⌫", "="});
    layout->addWidget(pad);

    auto *hint = new QLabel(Theme::syntaxHint());
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #8a8375;");
    layout->addWidget(hint);

    auto *buttons = new QHBoxLayout;
    auto *calcBtn = new QPushButton("Вычислить");
    calcBtn->setDefault(true);
    auto *clearBtn = new QPushButton("Очистить");
    buttons->addWidget(calcBtn);
    buttons->addWidget(clearBtn);
    buttons->addStretch();
    layout->addLayout(buttons);

    result = new QLabel("Результат: —");
    result->setFont(QFont("Monospace", 15, QFont::Bold));
    result->setStyleSheet("color: #3f5f8f;");
    layout->addWidget(result);

    auto *analysis = new QGroupBox("Анализ функции");
    auto *analysisLayout = new QVBoxLayout(analysis);

    auto *kindRow = new QHBoxLayout;
    kindRow->addWidget(new QLabel("Что найти:"));
    analysisKind = new QComboBox;
    analysisKind->addItems({"Корни уравнения", "Производная в точке", "Определённый интеграл"});
    kindRow->addWidget(analysisKind, 1);
    analysisLayout->addLayout(kindRow);

    analysisInput = new QLineEdit("x^2 - 4 = 0");
    analysisInput->setFont(QFont("Monospace", 13));
    analysisInput->setPlaceholderText("уравнение f(x) = g(x) или функция f(x)");
    analysisLayout->addWidget(analysisInput);

    auto *rangeRow2 = new QHBoxLayout;
    aLabel = new QLabel("от");
    aBox = new QDoubleSpinBox;
    aBox->setRange(-1e6, 1e6);
    aBox->setDecimals(4);
    aBox->setValue(-10);
    bLabel = new QLabel("до");
    bBox = new QDoubleSpinBox;
    bBox->setRange(-1e6, 1e6);
    bBox->setDecimals(4);
    bBox->setValue(10);
    x0Label = new QLabel("x₀ =");
    x0Box = new QDoubleSpinBox;
    x0Box->setRange(-1e6, 1e6);
    x0Box->setDecimals(4);
    x0Box->setValue(0);
    rangeRow2->addWidget(aLabel);
    rangeRow2->addWidget(aBox);
    rangeRow2->addWidget(bLabel);
    rangeRow2->addWidget(bBox);
    rangeRow2->addWidget(x0Label);
    rangeRow2->addWidget(x0Box);
    rangeRow2->addStretch();
    analysisLayout->addLayout(rangeRow2);

    analyzeBtn = new QPushButton("Найти корни");
    analysisLayout->addWidget(analyzeBtn);

    analysisResult = new QLabel("Введите уравнение или функцию и нажмите кнопку");
    analysisResult->setWordWrap(true);
    analysisResult->setTextInteractionFlags(Qt::TextSelectableByMouse);
    analysisResult->setStyleSheet("color: #5b6472;");
    analysisLayout->addWidget(analysisResult);

    layout->addWidget(analysis);

    history = new QTextEdit;
    history->setReadOnly(true);
    history->setFont(QFont("Monospace", 11));
    history->setPlaceholderText("История вычислений");
    layout->addWidget(history, 1);

    connect(calcBtn, &QPushButton::clicked, this, &CalculatorTab::onCalculate);
    connect(clearBtn, &QPushButton::clicked, this, &CalculatorTab::onClear);
    connect(input, &QLineEdit::returnPressed, this, &CalculatorTab::onCalculate);
    connect(pad, &ExprPad::actionTriggered, this,
            [this](const QString &action)
            {
                if (action == "=")
                    onCalculate();
                else if (action == "C")
                    onClear();
            });

    connect(analyzeBtn, &QPushButton::clicked, this, &CalculatorTab::onAnalyze);
    connect(analysisInput, &QLineEdit::returnPressed, this, &CalculatorTab::onAnalyze);
    connect(analysisKind, &QComboBox::currentIndexChanged, this,
            [this]
            { updateAnalysisInputs(); });

    updateAnalysisInputs();
}

void CalculatorTab::updateAnalysisInputs()
{
    const int kind = analysisKind->currentIndex();
    const bool showRange = (kind != 1);
    const bool showPoint = (kind == 1);

    aLabel->setVisible(showRange);
    aBox->setVisible(showRange);
    bLabel->setVisible(showRange);
    bBox->setVisible(showRange);
    x0Label->setVisible(showPoint);
    x0Box->setVisible(showPoint);

    analyzeBtn->setText(kind == 0   ? "Найти корни"
                        : kind == 1 ? "Вычислить производную"
                                    : "Вычислить интеграл");
}

void CalculatorTab::onAnalyze()
{
    const QString text = analysisInput->text().trimmed();
    if (text.isEmpty())
        return;

    const std::string raw = text.toStdString();
    const std::string expr = num::toFunction(raw);
    const int kind = analysisKind->currentIndex();

    auto fmt = [](double v)
    { return QString::number(v, 'g', 10); };

    try
    {
        QString out;
        if (kind == 0)
        {
            const std::vector<double> roots = num::solve(raw, aBox->value(), bBox->value());
            if (roots.empty())
            {
                out = QString("Корней на [%1, %2] не найдено")
                          .arg(fmt(aBox->value()), fmt(bBox->value()));
            }
            else
            {
                out = QString("Корни на [%1, %2] (%3): ")
                          .arg(fmt(aBox->value()), fmt(bBox->value()))
                          .arg(int(roots.size()));
                const int shown = std::min<int>(int(roots.size()), 10);
                for (int i = 0; i < shown; ++i)
                {
                    if (i > 0)
                        out += "; ";
                    out += QString("x%1 = %2").arg(i + 1).arg(fmt(roots[i]));
                }
                if (int(roots.size()) > shown)
                    out += " …";
            }
        }
        else if (kind == 1)
        {
            const double x0 = x0Box->value();
            const double d = num::derivative(expr, x0);
            out = QString("f′(%1) ≈ %2").arg(fmt(x0), fmt(d));
        }
        else
        {
            const double a = aBox->value();
            const double b = bBox->value();
            const double value = num::integral(expr, a, b);
            out = QString("∫ от %1 до %2 f(x) dx ≈ %3")
                      .arg(fmt(a), fmt(b), fmt(value));
        }

        analysisResult->setText(out);
        analysisResult->setStyleSheet("color: #2f6b3a;");
    }
    catch (const std::exception &e)
    {
        analysisResult->setText("Ошибка: " + QString::fromStdString(e.what()));
        analysisResult->setStyleSheet("color: #b4553f;");
    }
}

void CalculatorTab::onCalculate()
{
    QString text = input->text().trimmed();
    if (text.isEmpty())
        return;

    try
    {
        Parser p;
        double value = p.evaluate(text.toStdString());
        QString res = QString::number(value, 'g', 12);
        result->setText("Результат: " + res);
        result->setStyleSheet("color: #3f5f8f;");
        history->append(text + " = " + res);
    }
    catch (const std::exception &e)
    {
        result->setText("Ошибка: " + QString::fromStdString(e.what()));
        result->setStyleSheet("color: #b4553f;");
    }
}

void CalculatorTab::onClear()
{
    input->clear();
    result->setText("Результат: —");
    result->setStyleSheet("color: #3f5f8f;");
}
