#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

class QApplication;

namespace Theme
{
    QColor paper();     // фон окна
    QColor surface();   // фон полей ввода, таблиц, графиков
    QColor ink();       // основной текст
    QColor accent();    // чернильный синий (акцент)
    QColor grid();      // сетка на графиках
    QColor border();    // рамки
    QColor marginRed(); // «красное поле» тетради / ошибки

    void apply(QApplication &app);
    QIcon appIcon();

    QString syntaxHint();
}
