#include "screens/CharacterIntroScreen.h"

#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include "widgets/UiKit.h"

namespace
{
    const int CARD_GAP = 40;
    const int DIALOGUE_HEIGHT = 300;
}

CharacterIntroScreen::CharacterIntroScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      typed(0),
      current(0),
{
    setBackTarget(ScreenId::CaseIntro);
    setBackground(":/assets/backgrounds/bg_office.jpg", 0.4);
    setFocusPolicy(Qt::StrongFocus);

    QLabel* kicker = Kit::label("THE PEOPLE OF THIS CASE", Kit::Text::LabelMd, "teal");
    caseTitle = Kit::label(QString(), Kit::Text::Display);
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(kicker);
    titleBlock->addWidget(caseTitle);

    counter = Kit::label(QString(), Kit::Text::LabelLg);
    connect(skip, &QPushButton::clicked, this, [this]() { finish(); });
    QHBoxLayout* top = new QHBoxLayout;
    top->addLayout(titleBlock, 1);
    top->addWidget(counter, 0, Qt::AlignVCenter);
    top->addSpacing(16);
    top->addWidget(skip, 0, Qt::AlignVCenter);



    QLabel* hint = Kit::label("CLICK ANYWHERE OR PRESS SPACE TO CONTINUE", Kit::Text::LabelSm, "muted");
    nextButton = Kit::button("NEXT", "primary", Kit::Text::LabelLg);
    nextButton->setMinimumWidth(200);
    connect(nextButton, &QPushButton::clicked, this, [this]() { advance(); });
    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(hint, 0, Qt::AlignVCenter);
    bottom->addStretch();
    bottom->addWidget(nextButton);

    QVBoxLayout* page = new QVBoxLayout(this);
    page->addLayout(top);
    page->addWidget(stage, 1);
}

void CharacterIntroScreen::refresh()
{
    BaseScreen::refresh();
    CaseRecord record;
    caseTitle->setText(currentCase(record) ? Kit::qs(record.title).toUpper() : QString("NO CASE OPEN"));
    total = manager.people().count(manager.openCaseId());
    if (total == 0) {
        return;
    }
    setFocus();
}

void CharacterIntroScreen::goBack()
{
    BaseScreen::goBack();
}

{
}
}

{
    Person person;
    if (!manager.people().getAt(manager.openCaseId(), index, person)) {
        finish();
        return;
    }
    bool suspect = person.type == "Suspect";
    QString name = Kit::qs(person.name);
    QString role = Kit::qs(person.role);
    if (suspect && !person.statement.empty()) {
    } else if (!suspect) {
    }
    QString note = QString("%1 · %2 · %3").arg(suspect ? "SUSPECT" : "WITNESS", Kit::qs(person.personId), Kit::qs(person.description).toUpper());
    dialogue->say(name.toUpper(), QString(QChar(0x201C)) + line + QChar(0x201D), note, suspect);
}

void CharacterIntroScreen::advance()
{
        return;
    }
        finish();
        return;
    }
    busy = true;
    int mine = ticket;
    int next = current + 1;
    stage->leave([this, mine, next]() {
        if (mine == ticket) {
            bringIn(next);
    }
    });
}

void CharacterIntroScreen::finish()
{
    emit navigateTo(ScreenId::InvestigationRoom);
}

void CharacterIntroScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Right) {
        advance();
    } else {
        BaseScreen::keyPressEvent(event);
    }
}

void CharacterIntroScreen::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        advance();
    }
    BaseScreen::mousePressEvent(event);
}
