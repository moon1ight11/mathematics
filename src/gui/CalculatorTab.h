#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QComboBox>
#include <QDoubleSpinBox>

class CalculatorTab : public QWidget
{
    Q_OBJECT
public:
    explicit CalculatorTab(QWidget *parent = nullptr);

private slots:
    void onCalculate();
    void onClear();
    void onAnalyze();

private:
    void updateAnalysisInputs();

    QLineEdit *input;
    QLabel *result;
    QTextEdit *history;

    QLineEdit *analysisInput;
    QComboBox *analysisKind;
    QDoubleSpinBox *aBox, *bBox, *x0Box;
    QLabel *aLabel, *bLabel, *x0Label;
    QPushButton *analyzeBtn;
    QLabel *analysisResult;
};
