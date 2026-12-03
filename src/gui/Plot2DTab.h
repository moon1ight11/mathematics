#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>

class PlotCanvas;

class Plot2DTab : public QWidget
{
    Q_OBJECT
public:
    explicit Plot2DTab(QWidget *parent = nullptr);

private slots:
    void onPlot();

private:
    QLineEdit *funcInput;
    QLineEdit *func2Input;
    QDoubleSpinBox *xMinBox;
    QDoubleSpinBox *xMaxBox;
    QCheckBox *derivBox;
    QCheckBox *areaBox;
    QPushButton *plotBtn;
    QLabel *statusLabel;
    PlotCanvas *canvas;
};
