#include "CalculatorTab.h"
#include "core/parser.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>
#include <QString>

CalculatorTab::CalculatorTab(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    input = new QLineEdit;
    input->setPlaceholderText("Введите выражение, например: 2 + 3 * 4");
    input->setFont(QFont("Monospace", 12));
    layout->addWidget(input);

    auto *buttons = new QHBoxLayout;
    auto *calcBtn = new QPushButton("Вычислить");
    auto *clearBtn = new QPushButton("Очистить");
    buttons->addWidget(calcBtn);
    buttons->addWidget(clearBtn);
    buttons->addStretch();
    layout->addLayout(buttons);

    result = new QLabel("Результат: —");
    result->setFont(QFont("Monospace", 14, QFont::Bold));
    layout->addWidget(result);

    history = new QTextEdit;
    history->setReadOnly(true);
    history->setFont(QFont("Monospace", 11));
    layout->addWidget(history);

    connect(calcBtn, &QPushButton::clicked, this, &CalculatorTab::onCalculate);
    connect(clearBtn, &QPushButton::clicked, this, &CalculatorTab::onClear);
    connect(input, &QLineEdit::returnPressed, this, &CalculatorTab::onCalculate);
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
        history->append(text + " = " + res);
    }
    catch (const std::exception &e)
    {
        result->setText("Ошибка: " + QString::fromStdString(e.what()));
    }
}

void CalculatorTab::onClear()
{
    input->clear();
    result->setText("Результат: —");
}