#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QStatusBar>
#include "gui/CalculatorTab.h"
#include "gui/SequencesTab.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("Mathematics");
    window.resize(900, 600);

    QTabWidget *tabs = new QTabWidget(&window);
    window.setCentralWidget(tabs);

    tabs->addTab(new CalculatorTab, "Калькулятор");
    tabs->addTab(new SequencesTab, "Последовательности");

    for (const QString &name : {"Графики 2D", "Графики 3D"})
    {
        QWidget *w = new QWidget;
        QVBoxLayout *l = new QVBoxLayout(w);
        l->addWidget(new QLabel("Скоро: " + name));
        tabs->addTab(w, name);
    }

    window.statusBar()->showMessage("Готово");
    window.show();
    return app.exec();
}