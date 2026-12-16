#include "widgets/ConfirmDialog.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include "widgets/UiKit.h"

bool ConfirmDialog::ask(QWidget* from, const QString& title, const QString& message, const QString& confirmText)
{
    QWidget* window = from->window();
    ConfirmDialog dialog(window, title, message, confirmText);
    dialog.setGeometry(window->rect());
    dialog.show();
    dialog.raise();
    dialog.loop.exec();
    return dialog.accepted;
}

ConfirmDialog::ConfirmDialog(QWidget* window, const QString& title, const QString& message, const QString& confirmText)
    : QWidget(window),
    accepted(false)
{
    window->installEventFilter(this);

    QFrame* box = new QFrame;
    box->setProperty("look", "danger");
    box->setAttribute(Qt::WA_StyledBackground);
    box->setFixedWidth(460);

    QLabel* warning = Kit::icon(Kit::Icon::Warning, 26, "error");
    QLabel* heading = Kit::label(title.toUpper(), Kit::Text::Heading, "error");
    QLabel* text = Kit::paragraph(message, Kit::Text::BodyMd);

    QVBoxLayout* words = new QVBoxLayout;
    words->setSpacing(4);
    words->addWidget(heading);
    words->addWidget(text);

    QHBoxLayout* top = new QHBoxLayout;
    top->setContentsMargins(24, 26, 24, 18);
    top->setSpacing(14);
    top->addWidget(warning, 0, Qt::AlignTop);
    top->addLayout(words, 1);

    QPushButton* cancel = Kit::button("CANCEL", "secondary");
    QPushButton* confirm = Kit::button(confirmText.toUpper(), "danger");
    cancel->setMinimumWidth(64);
    confirm->setMinimumWidth(64);
    connect(cancel, &QPushButton::clicked, this, [this]() { finish(false); });
    connect(confirm, &QPushButton::clicked, this, [this]() { finish(true); });

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->setContentsMargins(24, 16, 24, 26);
    buttons->setSpacing(12);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(confirm);

    QHBoxLayout* lineRow = new QHBoxLayout;
    lineRow->setContentsMargins(24, 0, 24, 0);
    lineRow->addWidget(Kit::divider());

    QVBoxLayout* boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(0, 0, 0, 0);
    boxLayout->setSpacing(0);
    boxLayout->addLayout(top);
    boxLayout->addLayout(lineRow);
    boxLayout->addLayout(buttons);

    holder = new QWidget;
    holder->installEventFilter(this);
    QVBoxLayout* holderLayout = new QVBoxLayout(holder);
    holderLayout->setContentsMargins(0, 9, 0, 0);
    holderLayout->addWidget(box);
    clip = Kit::paperclip(holder);

    QHBoxLayout* middle = new QHBoxLayout;
    middle->addStretch();
    middle->addWidget(holder);
    middle->addStretch();

    QVBoxLayout* page = new QVBoxLayout(this);
    page->addStretch();
    page->addLayout(middle);
    page->addStretch();

    setFocusPolicy(Qt::StrongFocus);
    cancel->setFocus();
}

void ConfirmDialog::finish(bool answer)
{
    accepted = answer;
    parentWidget()->removeEventFilter(this);
    hide();
    loop.quit();
}

bool ConfirmDialog::event(QEvent* event)
{
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    return QWidget::event(event);
}

bool ConfirmDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Resize) {
        if (watched == parentWidget()) {
            setGeometry(parentWidget()->rect());
        }
        else if (watched == holder) {
            clip->move(holder->width() - 32, 0);
            clip->raise();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ConfirmDialog::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        finish(false);
        return;
    }
    QWidget::keyPressEvent(event);
}

void ConfirmDialog::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    QColor dim = Kit::Color::Background;
    dim.setAlpha(204);
    painter.fillRect(rect(), dim);
}