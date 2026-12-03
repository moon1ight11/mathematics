#include <QApplication>
#include <QLabel>
#include <QMainWindow>
#include <QTabWidget>
#include <QStatusBar>
#include <QSurfaceFormat>
#include "gui/CalculatorTab.h"
#include "gui/SequencesTab.h"
#include "gui/Plot2DTab.h"
#include "gui/Plot3DTab.h"
#include "gui/Theme.h"

#ifndef MATH_VERSION
#define MATH_VERSION "dev"
#endif

int main(int argc, char *argv[])
{
    QSurfaceFormat format;
    format.setVersion(2, 1);
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    Theme::apply(app);

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Mathematics %1").arg(QString::fromLatin1(MATH_VERSION)));
    window.setWindowIcon(Theme::appIcon());
    window.resize(1000, 700);

    QTabWidget *tabs = new QTabWidget(&window);
    window.setCentralWidget(tabs);

    tabs->addTab(new CalculatorTab, "Калькулятор");
    tabs->addTab(new SequencesTab, "Последовательности");
    tabs->addTab(new Plot2DTab, "Графики 2D");
    tabs->addTab(new Plot3DTab, "Графики 3D");

    window.statusBar()->showMessage("Готово");

    auto *versionLabel = new QLabel(QStringLiteral("v%1").arg(QString::fromLatin1(MATH_VERSION)));
    versionLabel->setStyleSheet("color: #8a8375; padding-right: 8px;");
    window.statusBar()->addPermanentWidget(versionLabel);

    window.show();
    return app.exec();
}