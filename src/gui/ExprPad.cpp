#include "ExprPad.h"

#include <QFont>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>

namespace
{

    const QString kBackspace = QStringLiteral("⌫");

    bool isAction(const QString &token)
    {
        return token == QStringLiteral("=") || token == QStringLiteral("C") || token == kBackspace;
    }

    QString defaultTooltip(const QString &token)
    {
        if (token == QStringLiteral("="))
            return QStringLiteral("Вычислить выражение (Enter)");
        if (token == QStringLiteral("C"))
            return QStringLiteral("Очистить поле ввода");
        if (token == kBackspace)
            return QStringLiteral("Удалить символ слева от курсора");
        return QStringLiteral("Вставить «%1»").arg(token);
    }

} // namespace

ExprPad::ExprPad(QWidget *parent) : QWidget(parent)
{
    grid_ = new QGridLayout(this);
    grid_->setContentsMargins(0, 0, 0, 0);
    grid_->setSpacing(4);
}

void ExprPad::setTarget(QLineEdit *edit)
{
    target_ = edit;
}

void ExprPad::configureButtons(int minWidth, int minHeight, int fontPointSize)
{
    minWidth_ = minWidth;
    minHeight_ = minHeight;
    fontPt_ = fontPointSize;
}

void ExprPad::addRow(const QStringList &tokens, const QStringList &tooltips)
{
    for (int i = 0; i < tokens.size(); ++i)
    {
        const QString token = tokens.at(i);

        QString label = token;
        if (label.size() > 1 && label.endsWith(QLatin1Char('(')))
            label.chop(1);

        auto *button = new QPushButton(label);
        button->setMinimumSize(minWidth_, minHeight_);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        if (fontPt_ > 0)
        {
            QFont f = button->font();
            f.setPointSize(fontPt_);
            button->setFont(f);
        }

        const QString tip = (i < tooltips.size() && !tooltips.at(i).isEmpty())
                                ? tooltips.at(i)
                                : defaultTooltip(token);
        button->setToolTip(tip);

        connect(button, &QPushButton::clicked, this, [this, token]
                { handleButton(token); });
        grid_->addWidget(button, nextRow_, i);
    }
    ++nextRow_;
}

void ExprPad::handleButton(const QString &text)
{
    if (!isAction(text))
    {
        if (target_)
        {
            target_->insert(text);
            target_->setFocus();
        }
        return;
    }

    if (text == QStringLiteral("C"))
    {
        if (target_)
            target_->clear();
    }
    else if (text == kBackspace)
    {
        if (target_ && target_->cursorPosition() > 0)
        {
            const int pos = target_->cursorPosition();
            target_->setCursorPosition(pos - 1);
            target_->del();
        }
    }

    emit actionTriggered(text);
}
