#pragma once

#include <QList>
#include <QWidget>
#include <QStringList>

class QLineEdit;
class QGridLayout;

class ExprPad : public QWidget
{
    Q_OBJECT
public:
    explicit ExprPad(QWidget *parent = nullptr);

    void setTarget(QLineEdit *edit);
    void addTarget(QLineEdit *edit);
    void configureButtons(int minWidth, int minHeight, int fontPointSize = 0);
    void addRow(const QStringList &tokens, const QStringList &tooltips = QStringList());

signals:
    void actionTriggered(const QString &action);

private:
    void handleButton(const QString &text);
    QLineEdit *activeTarget() const;

    QList<QLineEdit *> targets_;
    QGridLayout *grid_;
    int nextRow_ = 0;
    int minWidth_ = 40;
    int minHeight_ = 32;
    int fontPt_ = 0;
};
