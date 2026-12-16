#include "screens/ConclusionScreen.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QVBoxLayout>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/Panel.h"
#include "widgets/PersonCard.h"
#include "widgets/UiKit.h"

namespace
{
    const int CARD_COLUMNS = 3;
}

ConclusionScreen::ConclusionScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent)
{
    setBackTarget(ScreenId::InvestigationRoom);

    Panel* panel = new Panel;
    panel->setFixedWidth(944);
    banner = new BrushBanner;

    QLabel* question = Kit::label("WHO DID IT?", Kit::Text::Display);
    question->setAlignment(Qt::AlignCenter);
    QLabel* hint = Kit::label("SELECT THE PRIME SUSPECT TO CLOSE THE CASE FILE", Kit::Text::Title, "muted");
    QFont hintFont = hint->font();
    hintFont.setPixelSize(14);
    hintFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.8);
    hint->setFont(hintFont);
    hint->setAlignment(Qt::AlignCenter);

    QWidget* cards = new QWidget;
    cardsGrid = new QGridLayout(cards);
    cardsGrid->setContentsMargins(0, 0, 0, 0);
    cardsGrid->setHorizontalSpacing(26);
    cardsGrid->setVerticalSpacing(16);

    Panel* note = new Panel("inset");
    noteIcon = Kit::icon(Kit::Icon::Description, 16, "teal");
    noteText = Kit::label(QString(), Kit::Text::BodySm);
    QHBoxLayout* noteRow = new QHBoxLayout(note);
    noteRow->setContentsMargins(12, 10, 18, 10);
    noteRow->setSpacing(10);
    noteRow->addWidget(noteIcon);
    noteRow->addWidget(noteText);

    submitButton = Kit::button("SUBMIT CONCLUSION", "primary", Kit::Text::LabelLg);
    submitButton->setMinimumSize(206, 52);
    connect(submitButton, &QPushButton::clicked, this, [this]() { submit(); });

    QHBoxLayout* actions = new QHBoxLayout;
    actions->addWidget(note, 0, Qt::AlignVCenter);
    actions->addStretch();
    actions->addWidget(submitButton);

    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    QHBoxLayout* cardsRow = new QHBoxLayout;
    cardsRow->addStretch();
    cardsRow->addWidget(cards);
    cardsRow->addStretch();

    panelLayout->setContentsMargins(36, 36, 36, 36);
    panelLayout->setSpacing(0);
    panelLayout->addWidget(banner);
    panelLayout->addSpacing(22);
    panelLayout->addWidget(question);
    panelLayout->addSpacing(2);
    panelLayout->addWidget(hint);
    panelLayout->addSpacing(34);
    panelLayout->addLayout(cardsRow);
    panelLayout->addSpacing(32);
    panelLayout->addWidget(Kit::divider());
    panelLayout->addSpacing(32);
    panelLayout->addLayout(actions);

    BottomBar* bottom = new BottomBar(false);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(16, 24, 16, 12);
    page->setSpacing(0);
    QHBoxLayout* middle = new QHBoxLayout;
    middle->addStretch();
    middle->addWidget(panel);
    middle->addStretch();

    page->addStretch(2);
    page->addLayout(middle);
    page->addStretch(3);
    page->addSpacing(16);
    page->addWidget(bottom);
}

void ConclusionScreen::showNote(bool problem, const QString& text)
{
    noteIcon->setText(QString(QChar(problem ? Kit::Icon::Error : Kit::Icon::Description)));
    Kit::setTone(noteIcon, problem ? "error" : "teal");
    Kit::setTone(noteText, problem ? "error" : "");
    noteText->setText(text);
}

void ConclusionScreen::fillSuspects(const std::string& caseId)
{
    QLayoutItem* item = cardsGrid->takeAt(0);
    while (item != nullptr) {
        delete item->widget();
        delete item;
        item = cardsGrid->takeAt(0);
    }

    int total = manager.people().count(caseId);
    int placed = 0;
    for (int i = 0; i < total; ++i) {
        Person person;
        if (!manager.people().getAt(caseId, i, person) || person.type != "Suspect") {
            continue;
        }
        PersonCard* card = new PersonCard(person, PersonCard::Look::Suspect);
        connect(card, &QAbstractButton::clicked, this, [this, card]() { pick(card); });
        cardsGrid->addWidget(card, placed / CARD_COLUMNS, placed % CARD_COLUMNS);
        ++placed;
    }
}

void ConclusionScreen::pick(PersonCard* chosen)
{
    chosenId = chosen->personId();
    for (int i = 0; i < cardsGrid->count(); ++i) {
        PersonCard* card = dynamic_cast<PersonCard*>(cardsGrid->itemAt(i)->widget());
        if (card != nullptr) {
            card->setChecked(card == chosen);
        }
    }
    showNote(false, "Submit? The case will close.");
}

void ConclusionScreen::refresh()
{
    chosenId.clear();
    CaseRecord record;
    if (!currentCase(record)) {
        banner->setText("NO CASE OPEN");
        fillSuspects(std::string());
        showNote(true, "Open a case from the Case Archives first.");
        submitButton->setEnabled(false);
        BaseScreen::refresh();
        return;
    }

    banner->setText("SUBMIT YOUR CONCLUSION - CASE " + Kit::digitsOf(record.caseId));
    fillSuspects(record.caseId);
    submitButton->setEnabled(cardsGrid->count() > 0);
    if (cardsGrid->count() == 0) {
        showNote(true, "This case has no suspects.");
    }
    else {
        showNote(false, "Submit? The case will close.");
    }
    BaseScreen::refresh();
}

void ConclusionScreen::submit()
{
    if (chosenId.empty()) {
        showNote(true, "Choose a suspect first.");
        return;
    }

    CaseRecord record;
    currentCase(record);
    QString caseLine = QString("CASE %1 · %2").arg(Kit::digitsOf(record.caseId), Kit::qs(record.title).toUpper());

    bool correct = false;
    Solution revealed;
    Result result = manager.submitConclusion(chosenId, correct, revealed);
    if (!result.success) {
        showNote(true, Kit::qs(result.message));
        return;
    }

    emit concluded(correct, caseLine, Kit::qs(revealed.explanation));
    emit navigateTo(ScreenId::Result);
}
