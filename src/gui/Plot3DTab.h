#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>

class SurfaceView;

class Plot3DTab : public QWidget
{
    Q_OBJECT
public:
    explicit Plot3DTab(QWidget *parent = nullptr);

private slots:
    void onPlot();
    void onGridToggled(bool on);

private:
    QLineEdit *funcInput;
    QDoubleSpinBox *xMinBox, *xMaxBox;
    QDoubleSpinBox *yMinBox, *yMaxBox;
    QSpinBox *resBox;
    QCheckBox *gridBox;
    QPushButton *plotBtn;
    QLabel *statusLabel;
    SurfaceView *view;
};
