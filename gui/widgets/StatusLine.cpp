#include "widgets/StatusLine.h"

#include <QHBoxLayout>
#include <QLabel>
#include "widgets/UiKit.h"

StatusLine::StatusLine(bool boxed, QWidget* parent)
    : QFrame(parent)
{
    setProperty("status", boxed ? "box" : "line");
    setProperty("state", "done");
    setAttribute(Qt::WA_StyledBackground);

    iconLabel = Kit::icon(Kit::Icon::Check, 16, "teal");
    textLabel = Kit::label(QString(), Kit::Text::LabelMd);
    textLabel->setTextInteractionFlags(Qt::NoTextInteraction);

    QHBoxLayout* row = new QHBoxLayout(this);
    row->setContentsMargins(boxed ? 12 : 0, boxed ? 6 : 10, boxed ? 12 : 0, boxed ? 6 : 0);
    row->setSpacing(8);
    row->addWidget(iconLabel);
    row->addWidget(textLabel, 1);
}

void StatusLine::showDone(const QString& text)
{
    showResult(true, text);
}

void StatusLine::showError(const QString& text)
{
    showResult(false, text);
}

void StatusLine::showResult(bool success, const QString& text)
{
    iconLabel->setText(QString(QChar(success ? Kit::Icon::Check : Kit::Icon::Error)));
    Kit::setTone(iconLabel, success ? "teal" : "error");
    Kit::setTone(textLabel, success ? "" : "error");
    textLabel->setText(text);
    setProperty("state", success ? "done" : "error");
    Kit::repolish(this);
}

QString StatusLine::text() const
{
    return textLabel->text();
}
