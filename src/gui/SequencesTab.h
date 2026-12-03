#pragma once
#include <QWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>

class SequencesTab : public QWidget {
    Q_OBJECT
public:
    explicit SequencesTab(QWidget *parent = nullptr);

private slots:
    void onGenerate();
    void onTypeChanged(int index);

private:
    QComboBox *typeBox;
    QSpinBox *countBox;
    QSpinBox *kBox;          
    QLabel   *kLabel;       
    QPushButton *generateBtn;
    QTableWidget *table;
};