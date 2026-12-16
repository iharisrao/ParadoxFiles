#include "screens/InterviewsScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/CaseHeader.h"
#include "widgets/Panel.h"
#include "widgets/RecordRow.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

namespace
{
    void clearLayout(QLayout* layout, int keep)
    {
        while (layout->count() > keep) {
            QLayoutItem* item = layout->takeAt(0);
            delete item->widget();
            delete item;
        }
    }

    QString firstName(const Person& person)
    {
        return person.role.empty() ? Kit::qs(person.name) : Kit::qs(person.role);
    }
}

InterviewsScreen::InterviewsScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      hasTranscript(false)
{
    setBackTarget(ScreenId::InvestigationRoom);

    header = new CaseHeader(manager, ScreenId::Interviews);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("INTERVIEWS", Kit::Text::Display);
    subtitle = Kit::label(QString(), Kit::Text::Title, "muted");
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    QHBoxLayout* top = new QHBoxLayout;
    top->setSpacing(24);
    top->addLayout(titleBlock, 4);
    top->addWidget(buildQueueStrip(), 8, Qt::AlignVCenter);

    QHBoxLayout* panels = new QHBoxLayout;
    panels->setSpacing(24);
    panels->addWidget(buildRosterPanel(), 4);
    panels->addWidget(buildTranscriptPanel(), 8);

    bottom = new BottomBar(true);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });
    connect(bottom, &BottomBar::undoClicked, this, [this]() { performUndo(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 22, 32, 14);
    page->setSpacing(18);
    page->addWidget(header);
    page->addLayout(top);
    page->addLayout(panels, 1);
    page->addWidget(bottom);
}

QWidget* InterviewsScreen::buildQueueStrip()
{
    Panel* strip = new Panel("inset");
    strip->setFixedHeight(48);

    QLabel* front = Kit::label("FRONT", Kit::Text::LabelSm, "teal");
    QLabel* rear = Kit::label("REAR", Kit::Text::LabelSm, "muted");
    queueChips = new QHBoxLayout;
    queueChips->setSpacing(8);
    queueChips->addStretch();
    queueSize = Kit::label(QString(), Kit::Text::LabelMd);

    QHBoxLayout* row = new QHBoxLayout(strip);
    row->setContentsMargins(20, 0, 20, 0);
    row->setSpacing(10);
    row->addWidget(front);
    row->addWidget(Kit::icon(Kit::Icon::ArrowForward, 14, "teal"));
    row->addLayout(queueChips, 1);
    row->addWidget(Kit::icon(Kit::Icon::ArrowForward, 14, "muted"));
    row->addWidget(rear);
    row->addSpacing(8);
    row->addWidget(Kit::divider(true));
    row->addSpacing(8);
    row->addWidget(queueSize);
    return strip;
}

QWidget* InterviewsScreen::buildRosterPanel()
{
    Panel* panel = new Panel;

    QWidget* rowsHolder = new QWidget;
    rowsLayout = new QVBoxLayout(rowsHolder);
    rowsLayout->setContentsMargins(0, 0, 0, 0);
    rowsLayout->setSpacing(8);
    rowsLayout->addStretch();
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(rowsHolder);

    queueButton = Kit::button("ADD TO QUEUE", "primary");
    connect(queueButton, &QPushButton::clicked, this, [this]() { addToQueue(); });
    rosterStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(20, 24, 20, 20);
    layout->setSpacing(16);
    layout->addWidget(Kit::label("WITNESS ROSTER", Kit::Text::Heading));
    layout->addWidget(scroll, 1);
    layout->addWidget(queueButton);
    layout->addWidget(rosterStatus);
    return panel;
}

QWidget* InterviewsScreen::buildTranscriptPanel()
{
    Panel* panel = new Panel;
    transcriptBanner = new BrushBanner;

    Panel* box = new Panel("inset");
    questionLabel = Kit::label("[DETECTIVE]", Kit::Text::LabelSm, "teal");
    questionText = Kit::paragraph(QString(), Kit::Text::BodyMd);
    answerLabel = Kit::label(QString(), Kit::Text::LabelSm, "teal");
    answerText = Kit::paragraph(QString(), Kit::Text::BodyMd);
    QVBoxLayout* boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(8, 10, 8, 14);
    boxLayout->setSpacing(4);
    boxLayout->addWidget(questionLabel);
    boxLayout->addWidget(questionText);
    boxLayout->addSpacing(8);
    boxLayout->addWidget(Kit::divider());
    boxLayout->addSpacing(8);
    boxLayout->addWidget(answerLabel);
    boxLayout->addWidget(answerText);

    Panel* emptyBox = new Panel("inset");
    QLabel* emptyText = Kit::paragraph("No interview yet. Add witnesses to the queue, then press INTERVIEW NEXT. "
                                       "The witness at the front of the queue is interviewed first.",
                                       Kit::Text::BodyMd, "muted");
    QVBoxLayout* emptyLayout = new QVBoxLayout(emptyBox);
    emptyLayout->setContentsMargins(12, 12, 12, 14);
    emptyLayout->addWidget(emptyText);

    transcriptPages = new QStackedWidget;
    transcriptPages->addWidget(box);
    transcriptPages->addWidget(emptyBox);
    transcriptPages->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    interviewButton = Kit::button("INTERVIEW NEXT", "primary");
    interviewButton->setMinimumWidth(150);
    connect(interviewButton, &QPushButton::clicked, this, [this]() { interviewNext(); });
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(interviewButton);

    transcriptStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(18);
    layout->addWidget(transcriptBanner);
    layout->addWidget(transcriptPages);
    layout->addStretch();
    layout->addLayout(buttons);
    layout->addWidget(transcriptStatus);
    return panel;
}

bool InterviewsScreen::showsUndo() const
{
    return true;
}

void InterviewsScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());
}

int InterviewsScreen::witnessCount(int& interviewed) const
{
    interviewed = 0;
    int total = 0;
    std::string caseId = manager.openCaseId();
    int people = manager.people().count(caseId);
    for (int i = 0; i < people; ++i) {
        Person person;
        if (manager.people().getAt(caseId, i, person) && person.type == "Witness") {
            ++total;
            if (person.interviewed) {
                ++interviewed;
            }
        }
    }
    return total;
}

void InterviewsScreen::refresh()
{
    bool open = manager.hasOpenCase();
    subtitle->setText(open ? QString("CASE FILE %1 · QUEUE (FIFO)").arg(Kit::digitsOf(manager.openCaseId()))
                           : QString("NO CASE OPEN · QUEUE (FIFO)"));
    if (transcriptCase != manager.openCaseId()) {
        transcriptCase = manager.openCaseId();
        hasTranscript = false;
        selectedId.clear();
    }

    rebuildQueue();
    rebuildRoster();
    showTranscript();
    syncChrome();

    if (!open) {
        rosterStatus->showError("Open a case first.");
        transcriptStatus->showError("No case is open.");
    } else {
        int interviewed = 0;
        int total = witnessCount(interviewed);
        if (total == 0) {
            rosterStatus->showError("This case has no witnesses.");
        } else if (interviewed == total) {
            rosterStatus->showDone(QString("All %1 witnesses interviewed.").arg(total));
        } else {
            rosterStatus->showDone(QString("%1 of %2 witnesses interviewed.").arg(interviewed).arg(total));
        }
        if (manager.interviewQueue().isEmpty()) {
            transcriptStatus->showDone(hasTranscript ? QString("Transcript loaded. Interview queue is empty.")
                                                     : QString("Interview queue is empty."));
        } else {
            transcriptStatus->showDone(QString("%1 waiting in the queue.").arg(manager.interviewQueue().size()));
        }
    }
    BaseScreen::refresh();
}

void InterviewsScreen::rebuildQueue()
{
    clearLayout(queueChips, 1);
    int waiting = manager.interviewQueue().size();
    if (waiting == 0) {
        QLabel* empty = Kit::label("No witnesses waiting for an interview.", Kit::Text::BodySm, "muted");
        queueChips->insertWidget(0, empty);
    }
    std::string caseId = manager.openCaseId();
    for (int i = 0; i < waiting; ++i) {
        std::string personId;
        if (!manager.interviewQueue().getAt(i, personId)) {
            continue;
        }
        Person person;
        QString name = manager.people().searchPerson(caseId, personId, person) ? firstName(person).toUpper()
                                                                                : Kit::qs(personId);
        QLabel* chip = Kit::tag(name, i == 0 ? "front" : "chip");
        queueChips->insertWidget(queueChips->count() - 1, chip);
    }
    queueSize->setText(QString("QUEUE SIZE: %1").arg(waiting));
}

void InterviewsScreen::rebuildRoster()
{
    clearLayout(rowsLayout, 1);
    std::string caseId = manager.openCaseId();
    int people = manager.people().count(caseId);
    bool selectionValid = false;
    for (int i = 0; i < people; ++i) {
        Person person;
        if (!manager.people().getAt(caseId, i, person) || person.type != "Witness") {
            continue;
        }
        if (person.personId == selectedId) {
            selectionValid = true;
        }
        RecordRow* row = new RecordRow(QString("%1 · %2").arg(Kit::qs(person.personId), firstName(person)),
                                       Kit::qs(person.name).toUpper());
        if (person.interviewed) {
            row->setTag("INTERVIEWED", RecordRow::Tone::Muted);
        } else if (manager.interviewQueue().contains(person.personId)) {
            row->setTag("IN QUEUE", RecordRow::Tone::Teal);
        } else {
            row->setTag("WAITING", RecordRow::Tone::Muted);
        }
        row->setProperty("recordId", Kit::qs(person.personId));
        std::string id = person.personId;
        connect(row, &QAbstractButton::clicked, this, [this, id]() { selectWitness(id); });
        rowsLayout->insertWidget(rowsLayout->count() - 1, row);
    }

    if (!selectionValid) {
        selectedId.clear();
        for (int i = 0; i < people; ++i) {
            Person person;
            if (manager.people().getAt(caseId, i, person) && person.type == "Witness"
                && !person.interviewed && !manager.interviewQueue().contains(person.personId)) {
                selectedId = person.personId;
                break;
            }
        }
    }
    selectWitness(selectedId);
}

void InterviewsScreen::selectWitness(const std::string& personId)
{
    selectedId = personId;
    for (int i = 0; i < rowsLayout->count(); ++i) {
        RecordRow* row = dynamic_cast<RecordRow*>(rowsLayout->itemAt(i)->widget());
        if (row != nullptr) {
            row->setCurrent(!personId.empty() && row->property("recordId").toString() == Kit::qs(personId));
        }
    }
    updateButtons();

    Person person;
    if (!personId.empty() && manager.people().searchPerson(manager.openCaseId(), personId, person)) {
        if (person.interviewed) {
            rosterStatus->showDone(firstName(person) + " has already been interviewed.");
        } else if (manager.interviewQueue().contains(person.personId)) {
            rosterStatus->showDone(firstName(person) + " is waiting in the queue.");
        } else {
            rosterStatus->showDone(firstName(person) + " ready to enqueue.");
        }
    }
}

void InterviewsScreen::updateButtons()
{
    Person person;
    bool canQueue = !selectedId.empty()
        && manager.people().searchPerson(manager.openCaseId(), selectedId, person)
        && !person.interviewed
        && !manager.interviewQueue().contains(selectedId);
    queueButton->setEnabled(canQueue);
    interviewButton->setEnabled(!manager.interviewQueue().isEmpty());
}

void InterviewsScreen::showTranscript()
{
    if (!hasTranscript) {
        transcriptBanner->setText("LAST STATEMENT - NONE YET");
        transcriptPages->setCurrentIndex(1);
        return;
    }

    transcriptBanner->setText("LAST STATEMENT - " + firstName(lastWitness).toUpper());
    CaseRecord record;
    QString question = "Tell me what you saw that evening.";
    if (currentCase(record) && !record.incidentTime.empty()) {
        question = "Where were you at " + Kit::qs(record.incidentTime) + "?";
    }
    Kit::setParagraph(questionText, question, Kit::Text::BodyMd);
    answerLabel->setText("[" + firstName(lastWitness).toUpper() + "]");
    QString answer = lastWitness.statement.empty() ? QString("I have nothing to add.") : Kit::qs(lastWitness.statement);
    Kit::setParagraph(answerText, answer, Kit::Text::BodyMd);
    transcriptPages->setCurrentIndex(0);
}

void InterviewsScreen::addToQueue()
{
    if (selectedId.empty()) {
        rosterStatus->showError("Select a witness first.");
        return;
    }
    Result result = manager.requestInterview(selectedId);
    if (!result.success) {
        rosterStatus->showError(Kit::qs(result.message));
        return;
    }
    std::string added = selectedId;
    selectedId.clear();
    rebuildQueue();
    rebuildRoster();
    syncChrome();
    rosterStatus->showDone(Kit::qs(result.message));
    transcriptStatus->showDone(QString("Enqueued at the rear. Queue size %1.").arg(manager.interviewQueue().size()));
    emit notify(QString("Added %1 to the queue.").arg(Kit::qs(added)), Notice::Done);
}

void InterviewsScreen::interviewNext()
{
    Person witness;
    Result result = manager.interviewNext(witness);
    if (!result.success) {
        transcriptStatus->showError(Kit::qs(result.message));
        updateButtons();
        return;
    }
    lastWitness = witness;
    hasTranscript = true;
    rebuildQueue();
    rebuildRoster();
    showTranscript();
    syncChrome();
    transcriptStatus->showDone(Kit::qs(result.message) + " Dequeued from the front.");
}

void InterviewsScreen::undoFinished(const QString&, const Result& result)
{
    syncChrome();
    if (result.success) {
        transcriptStatus->showDone(Kit::qs(result.message));
    } else {
        transcriptStatus->showError(Kit::qs(result.message));
    }
}
