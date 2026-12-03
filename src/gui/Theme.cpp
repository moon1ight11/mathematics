#include "Theme.h"

#include <QApplication>
#include <QFont>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyleFactory>

namespace Theme
{

    QColor paper() { return QColor(0xf8, 0xf5, 0xec); }
    QColor surface() { return QColor(0xff, 0xfd, 0xf7); }
    QColor ink() { return QColor(0x2d, 0x31, 0x42); }
    QColor accent() { return QColor(0x3f, 0x5f, 0x8f); }
    QColor grid() { return QColor(0xdc, 0xd5, 0xc3); }
    QColor border() { return QColor(0xd9, 0xd0, 0xbb); }
    QColor marginRed() { return QColor(0xb4, 0x55, 0x3f); }

    namespace
    {

        void paintIcon(QPainter &p, int size)
        {
            const qreal s = size;
            const qreal radius = s * 0.22;

            p.setRenderHint(QPainter::Antialiasing, true);
            p.setPen(QPen(border(), qMax(1.0, s / 64.0)));
            p.setBrush(QColor(0xfb, 0xf7, 0xec));
            p.drawRoundedRect(QRectF(0.5, 0.5, s - 1.0, s - 1.0), radius, radius);

            QFont f;
            f.setFamilies({QStringLiteral("DejaVu Serif"), QStringLiteral("Georgia"),
                           QStringLiteral("Times New Roman"), QStringLiteral("serif")});
            f.setStyleHint(QFont::Serif);
            f.setBold(true);
            f.setPixelSize(int(s * 0.60));
            p.setFont(f);
            p.setPen(accent());
            p.drawText(QRectF(0, 0, s, s * 1.02), Qt::AlignCenter, QStringLiteral("π"));

            if (size >= 32)
            {
                const qreal dot = s * 0.13;
                p.setPen(Qt::NoPen);
                p.setBrush(marginRed());
                p.drawRoundedRect(QRectF(s * 0.15, s * 0.15, dot, dot), dot * 0.35, dot * 0.35);
            }
        }

    } // namespace

    QIcon appIcon()
    {
        QIcon icon;
        for (int size : {16, 24, 32, 48, 64, 128, 256, 512})
        {
            QPixmap pm(size, size);
            pm.fill(Qt::transparent);
            QPainter p(&pm);
            paintIcon(p, size);
            p.end();
            icon.addPixmap(pm);
        }
        return icon;
    }

    QString syntaxHint()
    {
        return QStringLiteral(
            "Доступно: + − * / ^ ! ( ), запятая между аргументами, константы pi и e, "
            "функции sin cos tan sqrt abs exp ln log pow min max. "
            "Ошибки: деление на 0, факториал нецелого или больше 170!, неизвестная переменная.");
    }

    void apply(QApplication &app)
    {
        app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

        QPalette pal;
        pal.setColor(QPalette::Window, paper());
        pal.setColor(QPalette::WindowText, ink());
        pal.setColor(QPalette::Base, surface());
        pal.setColor(QPalette::AlternateBase, QColor(0xf3, 0xef, 0xe4));
        pal.setColor(QPalette::Text, ink());
        pal.setColor(QPalette::Button, surface());
        pal.setColor(QPalette::ButtonText, ink());
        pal.setColor(QPalette::Highlight, accent());
        pal.setColor(QPalette::HighlightedText, QColor(0xff, 0xfd, 0xf7));
        pal.setColor(QPalette::ToolTipBase, surface());
        pal.setColor(QPalette::ToolTipText, ink());
        pal.setColor(QPalette::PlaceholderText, QColor(0x9a, 0x93, 0x82));
        pal.setColor(QPalette::Disabled, QPalette::Text, QColor(0xa4, 0x9c, 0x8b));
        pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0xa4, 0x9c, 0x8b));
        app.setPalette(pal);

        app.setStyleSheet(QStringLiteral(R"(
QWidget { background-color: #f8f5ec; color: #2d3142; }
QMainWindow, QDialog { background-color: #f8f5ec; }
QToolTip { background-color: #fffdf7; color: #2d3142; border: 1px solid #d9d0bb; padding: 4px; }

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QTextEdit, QPlainTextEdit {
    background-color: #fffdf7;
    border: 1px solid #d9d0bb;
    border-radius: 6px;
    padding: 4px 6px;
    selection-background-color: #c9d8ee;
    selection-color: #2d3142;
}
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus,
QTextEdit:focus, QPlainTextEdit:focus { border: 1px solid #6f8fbf; }
QComboBox QAbstractItemView { background-color: #fffdf7; border: 1px solid #d9d0bb; }

QPushButton {
    background-color: #fffdf7;
    border: 1px solid #d9d0bb;
    border-radius: 6px;
    padding: 4px 10px;
    color: #2d3142;
}
QPushButton:hover { background-color: #eef2f9; border-color: #b9c6da; }
QPushButton:pressed { background-color: #e0e8f4; }
QPushButton:default { border-color: #6f8fbf; }
QPushButton:disabled { color: #a49c8b; background-color: #f3efe4; }

QTabWidget::pane {
    border: 1px solid #ded7c6;
    border-radius: 8px;
    background-color: #fdfbf4;
    top: -1px;
}
QTabBar::tab {
    background: transparent;
    padding: 7px 16px;
    margin-right: 2px;
    border: 1px solid transparent;
    border-top-left-radius: 7px;
    border-top-right-radius: 7px;
    color: #5d6470;
}
QTabBar::tab:selected {
    background-color: #fdfbf4;
    border: 1px solid #ded7c6;
    border-bottom-color: #fdfbf4;
    color: #2d3142;
}
QTabBar::tab:hover { color: #2d3142; }

QHeaderView::section {
    background-color: #f1ecdf;
    border: none;
    border-right: 1px solid #e2dbc9;
    border-bottom: 1px solid #e2dbc9;
    padding: 4px;
    color: #4a505e;
}
QTableWidget, QTableView {
    background-color: #fffdf7;
    gridline-color: #e7e0cf;
    border: 1px solid #ded7c6;
    border-radius: 6px;
}
QTableWidget::item:selected { background-color: #dbe6f5; color: #2d3142; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #d8d0bd; border-radius: 5px; min-height: 24px; }
QScrollBar::handle:vertical:hover { background: #c3b9a2; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #d8d0bd; border-radius: 5px; min-width: 24px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

QStatusBar { color: #6b6f7a; }
QGroupBox { border: 1px solid #e0d8c5; border-radius: 8px; margin-top: 10px; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: #5b6472; }
QCheckBox, QLabel { background: transparent; }
)"));

        app.setWindowIcon(appIcon());
    }

} // namespace Theme
