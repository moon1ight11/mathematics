#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>

class CalculatorTab : public QWidget
{
    Q_OBJECT
public:
    explicit CalculatorTab(QWidget *parent = nullptr);

private slots:
    void onCalculate();
    void onClear();

private:
    QLineEdit *input;
    QLabel *result;
    QTextEdit *history;
};
