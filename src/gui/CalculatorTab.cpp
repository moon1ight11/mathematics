#include "CalculatorTab.h"
#include "ExprPad.h"
#include "Theme.h"
#include "core/parser.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>
#include <QSizePolicy>
#include <QString>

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
