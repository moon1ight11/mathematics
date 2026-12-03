#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QDoubleSpinBox>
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
    QDoubleSpinBox *xMinBox;
    QDoubleSpinBox *xMaxBox;
    QPushButton *plotBtn;
    QLabel *statusLabel;
    PlotCanvas *canvas;
};
