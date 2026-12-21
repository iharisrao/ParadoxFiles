#include "screens/CharacterIntroScreen.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include "widgets/DialogueBox.h"
#include "widgets/SceneStage.h"
#include "widgets/UiKit.h"

CharacterIntroScreen::CharacterIntroScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      current(0),
      total(0),
      ticket(0),
      busy(false)
{
    setBackTarget(ScreenId::CaseIntro);
    setFocusPolicy(Qt::StrongFocus);

    QLabel* kicker = Kit::label("THE PEOPLE OF THIS CASE", Kit::Text::LabelMd, "teal");
    caseTitle = Kit::label(QString(), Kit::Text::Display);
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(kicker);
    titleBlock->addWidget(caseTitle);

    counter = Kit::label(QString(), Kit::Text::LabelLg);
    QPushButton* skip = Kit::button("SKIP  ▶▶", "secondary");
    connect(skip, &QPushButton::clicked, this, [this]() { finish(); });
    QHBoxLayout* top = new QHBoxLayout;
    top->addLayout(titleBlock, 1);
    top->addWidget(counter, 0, Qt::AlignVCenter);
    top->addSpacing(16);
    top->addWidget(skip, 0, Qt::AlignVCenter);

    stage = new SceneStage(SceneStage::Mode::Spotlight);
    stage->setBackdrop(":/assets/backgrounds/bg_office.jpg");
    dialogue = new DialogueBox;
    dialogue->onClicked = [this]() { advance(); };
    stage->setOverlay(dialogue, 200);

    QLabel* hint = Kit::label("CLICK, SPACE OR ENTER TO CONTINUE · PEOPLE ARE READ FROM THE SINGLY LINKED LIST", Kit::Text::LabelSm, "muted");

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(40, 24, 40, 16);
    page->setSpacing(14);
    page->addLayout(top);
    page->addWidget(stage, 1);
    page->addWidget(hint);
}

void CharacterIntroScreen::refresh()
{
    BaseScreen::refresh();
    CaseRecord record;
    caseTitle->setText(currentCase(record) ? Kit::qs(record.title).toUpper() : QString("NO CASE OPEN"));
    total = manager.people().count(manager.openCaseId());
    ++ticket;
    busy = false;
    stage->clearActor();
    if (total == 0) {
        dialogue->showIdle("Nobody is on file for this case.");
        return;
    }
    dialogue->showIdle(QString());
    bringIn(0);
    setFocus();
}

void CharacterIntroScreen::goBack()
{
    ++ticket;
    BaseScreen::goBack();
}

void CharacterIntroScreen::bringIn(int index)
{
    Person person;
    if (!manager.people().getAt(manager.openCaseId(), index, person)) {
        finish();
        return;
    }
    current = index;
    busy = true;
    counter->setText(QString("%1 / %2").arg(index + 1).arg(total));
    stage->enter(Kit::qs(manager.openCaseId() + "_" + person.personId), person.type == "Suspect");
    dialogue->showIdle(QString());
    int mine = ticket;
    QTimer::singleShot(650, this, [this, mine]() {
        if (mine == ticket) {
            speak();
        }
    });
}

void CharacterIntroScreen::speak()
{
    Person person;
    if (!manager.people().getAt(manager.openCaseId(), current, person)) {
        return;
    }
    busy = false;
    bool suspect = person.type == "Suspect";
    QString name = Kit::qs(person.name);
    QString role = Kit::qs(person.role);
    QString line = role.isEmpty() ? QString("My name is %1.").arg(name) : QString("My name is %1. I'm the %2.").arg(name, role.toLower());
    if (suspect && !person.statement.empty()) {
        line += " " + Kit::qs(person.statement);
    } else if (!suspect) {
        line += " If you want to know what I saw, call me into the interrogation room.";
    }
    QString note = QString("%1 · %2 · %3").arg(suspect ? "SUSPECT" : "WITNESS", Kit::qs(person.personId), Kit::qs(person.description).toUpper());
    dialogue->say(name.toUpper(), QString(QChar(0x201C)) + line + QChar(0x201D), note, suspect);
}

void CharacterIntroScreen::advance()
{
    if (busy) {
        return;
    }
    if (dialogue->typing()) {
        dialogue->finish();
        return;
    }
    if (current + 1 >= total) {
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
    ++ticket;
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
