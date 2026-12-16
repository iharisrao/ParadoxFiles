#include "screens/CaseIntroScreen.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/Panel.h"
#include "widgets/PersonCard.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

namespace
{
    const int GRID_COLUMNS = 3;

    QWidget* briefingField(const QString& caption, QLabel* value)
    {
        QWidget* block = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(block);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);
        layout->addWidget(Kit::label(caption, Kit::Text::LabelSm, "muted"));
        layout->addWidget(value);
        return block;
    }
}

CaseIntroScreen::CaseIntroScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent)
{
    setBackTarget(ScreenId::CaseArchives);

    Panel* panel = new Panel;
    banner = new BrushBanner;
    banner->setFixedHeight(48);

    QHBoxLayout* columns = new QHBoxLayout;
    columns->setSpacing(32);
    columns->addWidget(buildBriefing(), 39);
    columns->addWidget(Kit::divider(true));
    columns->addWidget(buildPeople(), 61);

    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(24, 24, 24, 24);
    panelLayout->setSpacing(20);
    panelLayout->addWidget(banner);
    panelLayout->addLayout(columns, 1);

    beginButton = Kit::button("BEGIN INVESTIGATION", "primary", Kit::Text::LabelLg);
    beginButton->setMinimumSize(194, 48);
    connect(beginButton, &QPushButton::clicked, this, [this]() {
        emit navigateTo(ScreenId::InvestigationRoom);
        });

    BottomBar* bottom = new BottomBar(false);
    bottom->addRightWidget(beginButton);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(16, 60, 16, 12);
    page->setSpacing(0);
    page->addStretch(1);
    page->addWidget(panel);
    page->addStretch(1);
    page->addSpacing(16);
    page->addWidget(bottom);
}

QWidget* CaseIntroScreen::buildBriefing()
{
    QWidget* column = new QWidget;

    QLabel* heading = Kit::label("CASE BRIEFING", Kit::Text::Heading, "teal");
    summaryValue = Kit::paragraph(QString(), Kit::Text::BodyMd);
    locationValue = Kit::label(QString(), Kit::Text::BodyMd);
    locationValue->setWordWrap(true);
    timeValue = Kit::label(QString(), Kit::Text::BodyMd);
    difficultyValue = Kit::label(QString(), Kit::Text::BodyMd);
    statusValue = Kit::label(QString(), Kit::Text::BodyMd, "teal");

    QHBoxLayout* pair = new QHBoxLayout;
    pair->setSpacing(16);
    pair->addWidget(briefingField("DIFFICULTY", difficultyValue), 1);
    pair->addWidget(briefingField("STATUS", statusValue), 1);

    status = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(heading);
    layout->addWidget(Kit::divider());
    layout->addWidget(briefingField("SUMMARY", summaryValue));
    layout->addWidget(Kit::divider());
    layout->addWidget(briefingField("LOCATION", locationValue));
    layout->addWidget(Kit::divider());
    layout->addWidget(briefingField("TIME", timeValue));
    layout->addWidget(Kit::divider());
    layout->addLayout(pair);
    layout->addStretch();
    layout->addWidget(status);
    return column;
}

QWidget* CaseIntroScreen::buildPeople()
{
    QWidget* column = new QWidget;

    QLabel* heading = Kit::label("PEOPLE INVOLVED", Kit::Text::Heading);
    profiles = Kit::label(QString(), Kit::Text::LabelSm, "muted");
    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(heading);
    top->addStretch();
    top->addWidget(profiles);

    QWidget* gridHolder = new QWidget;
    peopleGrid = new QGridLayout(gridHolder);
    peopleGrid->setContentsMargins(0, 0, 4, 0);
    peopleGrid->setHorizontalSpacing(17);
    peopleGrid->setVerticalSpacing(10);
    peopleGrid->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(gridHolder);
    scroll->setMinimumHeight(2 * 179 + 12);

    QVBoxLayout* layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addLayout(top);
    layout->addWidget(scroll, 1);
    return column;
}

void CaseIntroScreen::clearPeople()
{
    QLayoutItem* item = peopleGrid->takeAt(0);
    while (item != nullptr) {
        if (item->widget() != nullptr) {
            delete item->widget();
        }
        delete item;
        item = peopleGrid->takeAt(0);
    }
}

void CaseIntroScreen::fillPeople(const std::string& caseId)
{
    clearPeople();
    int total = manager.people().count(caseId);
    for (int i = 0; i < total; ++i) {
        Person person;
        if (manager.people().getAt(caseId, i, person)) {
            PersonCard* card = new PersonCard(person, PersonCard::Look::Briefing);
            peopleGrid->addWidget(card, i / GRID_COLUMNS, i % GRID_COLUMNS);
        }
    }
    profiles->setText(QString("%1 PROFILES").arg(total));
}

void CaseIntroScreen::refresh()
{
    CaseRecord record;
    if (!currentCase(record)) {
        banner->setText("NO CASE OPEN");
        banner->setSideText(QString());
        Kit::setParagraph(summaryValue, "Open a case from the Case Archives first.", Kit::Text::BodyMd);
        locationValue->setText("-");
        timeValue->setText("-");
        difficultyValue->setText("-");
        statusValue->setText("-");
        clearPeople();
        profiles->setText("0 PROFILES");
        status->showError("No case is open.");
        beginButton->setEnabled(false);
        BaseScreen::refresh();
        return;
    }

    banner->setText(QString("CASE %1 - %2").arg(Kit::digitsOf(record.caseId), Kit::qs(record.title).toUpper()));
    banner->setSideText(Kit::qs(record.caseId));
    Kit::setParagraph(summaryValue, "\"" + Kit::qs(record.summary) + "\"", Kit::Text::BodyMd);
    locationValue->setText(Kit::qs(record.location));
    timeValue->setText(Kit::qs(record.incidentTime));
    difficultyValue->setText(Kit::qs(record.difficulty));
    statusValue->setText(Kit::qs(record.status));
    fillPeople(record.caseId);
    status->showDone("Dossier verified. Ready for investigation.");
    beginButton->setEnabled(true);
    BaseScreen::refresh();
}
