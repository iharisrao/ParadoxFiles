#include "screens/InterrogationScreen.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/CaseHeader.h"
#include "widgets/ChipFlow.h"
#include "widgets/DialogueBox.h"
#include "widgets/Panel.h"
#include "widgets/SceneStage.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

InterrogationScreen::InterrogationScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      talkStep(0),
      ticket(0)
{
    setBackTarget(ScreenId::InvestigationRoom);
    setFocusPolicy(Qt::StrongFocus);

    header = new CaseHeader(manager, ScreenId::Interviews);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("INTERROGATION ROOM", Kit::Text::Display);
    QLabel* subtitle = Kit::label("WITNESSES WAIT OUTSIDE IN A QUEUE · FIRST IN, FIRST OUT", Kit::Text::Title, "muted");
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    stage = new SceneStage(SceneStage::Mode::Interrogation);
    dialogue = new DialogueBox;
    dialogue->onClicked = [this]() { advanceTalk(); };
    stage->setOverlay(dialogue, 170);

    QHBoxLayout* body = new QHBoxLayout;
    body->setSpacing(20);
    body->addWidget(buildSidePanel(), 0);
    body->addWidget(stage, 1);

    bottom = new BottomBar(true);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });
    connect(bottom, &BottomBar::undoClicked, this, [this]() { performUndo(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 20, 32, 12);
    page->setSpacing(14);
    page->addWidget(header);
    page->addLayout(titleBlock);
    page->addLayout(body, 1);
    page->addWidget(bottom);
}

QWidget* InterrogationScreen::buildSidePanel()
{
    Panel* panel = new Panel("panel");
    panel->setFixedWidth(340);
    BrushBanner* banner = new BrushBanner("WITNESSES");
    banner->setCompact(true);
    rosterList = new QVBoxLayout;
    rosterList->setSpacing(8);

    QLabel* queueTitle = Kit::label("WAITING OUTSIDE  ·  FRONT → REAR", Kit::Text::LabelMd, "teal");
    queueChips = new ChipFlow;
    queueChips->setNumbered(true);
    queueCaption = Kit::label(QString(), Kit::Text::LabelSm, "muted");

    nextButton = Kit::button("BRING IN NEXT  ▶", "primary", Kit::Text::LabelLg);
    nextButton->setMinimumHeight(48);
    connect(nextButton, &QPushButton::clicked, this, [this]() { bringNext(); });
    status = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(20, 20, 20, 16);
    layout->setSpacing(12);
    layout->addWidget(banner);
    layout->addLayout(rosterList);
    layout->addWidget(Kit::divider());
    layout->addWidget(queueTitle);
    layout->addWidget(queueChips);
    layout->addWidget(queueCaption);
    layout->addStretch(1);
    layout->addWidget(nextButton);
    layout->addWidget(status);
    return panel;
}

void InterrogationScreen::refresh()
{
    BaseScreen::refresh();
    if (seenCase != manager.openCaseId()) {
        seenCase = manager.openCaseId();
        ++ticket;
        talkStep = 0;
        stage->clearActor();
        dialogue->showIdle("The room is empty. Call witnesses in from the list, then bring in the one at the front of the queue.");
    }
    rebuildRoster();
    rebuildQueue();
    syncChrome();
    if (!manager.hasOpenCase()) {
        status->showError("No case is open.");
    }
    setFocus();
}

bool InterrogationScreen::showsUndo() const
{
    return true;
}

void InterrogationScreen::undoFinished(const QString&, const Result& result)
{
    rebuildRoster();
    rebuildQueue();
    syncChrome();
    if (result.success) {
        status->showDone(Kit::qs(result.message));
    } else {
        status->showError(Kit::qs(result.message));
    }
}

void InterrogationScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());
}

void InterrogationScreen::rebuildRoster()
{
    while (rosterList->count() > 0) {
        QLayoutItem* item = rosterList->takeAt(0);
        delete item->widget();
        delete item;
    }
    std::string caseId = manager.openCaseId();
    int people = manager.people().count(caseId);
    int shown = 0;
    for (int i = 0; i < people; ++i) {
        Person person;
        if (!manager.people().getAt(caseId, i, person) || person.type != "Witness") {
            continue;
        }
        ++shown;
        bool queued = manager.interviewQueue().contains(person.personId);
        QWidget* row = new QWidget;
        QHBoxLayout* line = new QHBoxLayout(row);
        line->setContentsMargins(0, 0, 0, 0);
        line->setSpacing(8);
        QVBoxLayout* names = new QVBoxLayout;
        names->setSpacing(0);
        names->addWidget(Kit::label(Kit::qs(person.name), Kit::Text::LabelLg));
        names->addWidget(Kit::label(Kit::qs(person.role).toUpper(), Kit::Text::LabelSm, "muted"));
        line->addLayout(names, 1);
        if (person.interviewed) {
            line->addWidget(Kit::label("DONE ✓", Kit::Text::LabelSm, "teal"));
        } else if (queued) {
            line->addWidget(Kit::label("WAITING", Kit::Text::LabelSm, "muted"));
        } else {
            QPushButton* call = Kit::button("CALL IN", "secondary");
            std::string id = person.personId;
            connect(call, &QPushButton::clicked, this, [this, id]() { callIn(id); });
            line->addWidget(call);
        }
        rosterList->addWidget(row);
    }
    if (shown == 0) {
        rosterList->addWidget(Kit::label("No witnesses in this case.", Kit::Text::BodySm, "muted"));
    }
}

void InterrogationScreen::rebuildQueue()
{
    const Queue<std::string>& queue = manager.interviewQueue();
    queueChips->clear();
    for (int i = 0; i < queue.size(); ++i) {
        std::string id;
        Person person;
        if (queue.getAt(i, id) && manager.people().searchPerson(manager.openCaseId(), id, person)) {
            queueChips->addChip(Kit::qs(person.name));
        }
    }
    queueCaption->setText(queue.isEmpty() ? QString("Nobody is waiting.") : QString("%1 waiting · next: front of the queue").arg(queue.size()));
    nextButton->setEnabled(!queue.isEmpty());
}

void InterrogationScreen::callIn(const std::string& personId)
{
    Result result = manager.requestInterview(personId);
    if (!result.success) {
        status->showError(Kit::qs(result.message));
        return;
    }
    rebuildRoster();
    rebuildQueue();
    syncChrome();
    status->showDone(Kit::qs(result.message) + " Enqueued at the rear.");
}

void InterrogationScreen::bringNext()
{
    Person witness;
    Result result = manager.interviewNext(witness);
    if (!result.success) {
        status->showError(Kit::qs(result.message));
        return;
    }
    rebuildRoster();
    rebuildQueue();
    syncChrome();
    status->showDone(Kit::qs(result.message) + " Dequeued from the front.");
    ++ticket;
    int mine = ticket;
    talkStep = 0;
    dialogue->showIdle(QString());
    if (stage->hasActor()) {
        stage->leave([this, mine, witness]() {
            if (mine == ticket) {
                seat(witness);
            }
        });
    } else {
        seat(witness);
    }
}

void InterrogationScreen::seat(const Person& witness)
{
    seated = witness;
    stage->enter(Kit::qs(manager.openCaseId() + "_" + witness.personId), false);
    int mine = ticket;
    QTimer::singleShot(700, this, [this, mine]() {
        if (mine != ticket) {
            return;
        }
        CaseRecord record;
        QString question = "Tell me what you saw that evening.";
        if (currentCase(record) && !record.incidentTime.empty()) {
            question = "Where were you at " + Kit::qs(record.incidentTime) + ", and what did you see?";
        }
        talkStep = 1;
        dialogue->say("DETECTIVE", question, "CLICK TO HEAR THE ANSWER", false);
    });
}

void InterrogationScreen::advanceTalk()
{
    if (dialogue->typing()) {
        dialogue->finish();
        return;
    }
    if (talkStep == 1) {
        talkStep = 2;
        QString answer = seated.statement.empty() ? QString("I have nothing to add, detective.") : Kit::qs(seated.statement);
        dialogue->say(Kit::qs(seated.name).toUpper(), QString(QChar(0x201C)) + answer + QChar(0x201D),
                      "STATEMENT RECORDED · " + Kit::qs(seated.role).toUpper(), false);
    } else if (talkStep == 2) {
        talkStep = 3;
        dialogue->showIdle(manager.interviewQueue().isEmpty() ? QString("Nobody else is waiting. Call another witness in, or go back to the desk.")
                                                             : QString("Press BRING IN NEXT for the witness at the front of the queue."));
    }
}

void InterrogationScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        advanceTalk();
    } else {
        BaseScreen::keyPressEvent(event);
    }
}
