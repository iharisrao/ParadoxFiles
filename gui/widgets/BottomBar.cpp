#include "widgets/BottomBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "widgets/UiKit.h"

BottomBar::BottomBar(bool withUndo, QWidget* parent)
    : QWidget(parent),
      lastAction(nullptr),
      undoButton(nullptr)
{
    QPushButton* backButton = Kit::roundButton(Kit::Icon::ArrowBack);
    backButton->setToolTip("Back (Esc)");
    connect(backButton, &QPushButton::clicked, this, &BottomBar::backClicked);

    QHBoxLayout* row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);
    row->addWidget(backButton);
    row->addWidget(Kit::label("ESC", Kit::Text::LabelSm, "muted"));
    row->addStretch();

    rightSide = new QHBoxLayout;
    rightSide->setSpacing(16);
    row->addLayout(rightSide);

    if (withUndo) {
        lastAction = Kit::label(QString(), Kit::Text::LabelSm, "muted");
        undoButton = Kit::button("UNDO", "secondary", Kit::Text::LabelLg);
        undoButton->setIcon(Kit::glyphIcon(Kit::Icon::Undo, 16, Kit::Color::OnSurface));
        undoButton->setIconSize(QSize(16, 16));
        undoButton->setMinimumHeight(40);
        undoButton->setProperty("compact", true);
        connect(undoButton, &QPushButton::clicked, this, &BottomBar::undoClicked);

        QHBoxLayout* undoGroup = new QHBoxLayout;
        undoGroup->setSpacing(8);
        undoGroup->addWidget(Kit::label("CTRL+Z", Kit::Text::LabelSm, "muted"));
        undoGroup->addWidget(undoButton);
        rightSide->addWidget(lastAction);
        rightSide->addLayout(undoGroup);
        setLastAction(QString(), false);
    }

    QVBoxLayout* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(8);
    column->addWidget(Kit::divider());
    column->addLayout(row);
}

void BottomBar::setLastAction(const QString& label, bool canUndo)
{
    if (lastAction == nullptr) {
        return;
    }
    lastAction->setText("LAST ACTION: " + (label.isEmpty() ? QString("NONE") : label.toUpper()));
    undoButton->setEnabled(canUndo);
}

void BottomBar::addRightWidget(QWidget* widget)
{
    rightSide->addWidget(widget);
}
