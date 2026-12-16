#include "screens/CaseArchivesScreen.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <cmath>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/CaseCard.h"
#include "widgets/ConfirmDialog.h"
#include "widgets/Panel.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

class CaseCarousel : public QWidget
{
public:
    explicit CaseCarousel(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        previousCard = new CaseCard(false, this);
        mainCard = new CaseCard(true, this);
        nextCard = new CaseCard(false, this);
        setMinimumHeight(330);
    }

    void placeCards()
    {
        int mainHeight = mainCard->hasHeightForWidth() ? mainCard->heightForWidth(mainCard->width())
                                                       : mainCard->sizeHint().height();
        mainCard->resize(mainCard->width(), mainHeight);
        int groupHeight = mainHeight + 46;
        int top = qMax(0, (height() - groupHeight) / 2);
        mainCard->move((width() - mainCard->width()) / 2, top);

        int sideTop = top + (mainHeight - previousCard->height()) / 2;
        previousCard->move(0, sideTop);
        nextCard->move(width() - nextCard->width(), sideTop);
        update();
    }

    CaseCard* previousCard;
    CaseCard* mainCard;
    CaseCard* nextCard;

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        placeCards();
    }

    void paintEvent(QPaintEvent*) override
    {
        if (!nextCard->isVisible()) {
            return;
        }
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QRect card = mainCard->geometry();
        QPointF start(card.right() - 2, card.bottom() + 27);
        QPointF end(card.left() + 4, card.bottom() + 32);
        QPointF control(card.center().x(), card.bottom() + 70);

        QPainterPath arc;
        arc.moveTo(start);
        arc.quadTo(control, end);

        QColor teal = Kit::Color::Primary;
        teal.setAlpha(217);
        QPen pen(teal, 1.5, Qt::DashLine);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(arc);

        double angle = std::atan2(end.y() - control.y(), end.x() - control.x());
        QPointF tip = end;
        QPointF left(tip.x() - 8 * std::cos(angle - 0.45), tip.y() - 8 * std::sin(angle - 0.45));
        QPointF right(tip.x() - 8 * std::cos(angle + 0.45), tip.y() - 8 * std::sin(angle + 0.45));
        QPainterPath head;
        head.moveTo(tip);
        head.lineTo(left);
        head.lineTo(right);
        head.closeSubpath();
        painter.fillPath(head, teal);
    }
};

namespace
{
    const char* LEVELS[LEVEL_COUNT] = {"Easy", "Medium", "Hard"};

    QWidget* fieldBlock(const QString& caption, QWidget* field)
    {
        QWidget* block = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(block);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);
        layout->addWidget(Kit::label(caption, Kit::Text::LabelSm, "muted"));
        layout->addWidget(field);
        return block;
    }
}

CaseArchivesScreen::CaseArchivesScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      adding(true)
{
    setBackTarget(ScreenId::MainMenu);

    QLabel* title = Kit::label("CASE ARCHIVES", Kit::Text::Display);
    QLabel* subtitle = Kit::label("CIRCULAR LINKED LIST", Kit::Text::Title, "muted");

    QHBoxLayout* panels = new QHBoxLayout;
    panels->setSpacing(24);
    panels->addWidget(buildCarouselPanel(), 1);
    panels->addWidget(buildRecordsPanel());

    BottomBar* bottom = new BottomBar(false);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(16, 6, 16, 12);
    page->setSpacing(0);
    page->addWidget(title);
    page->addWidget(subtitle);
    page->addSpacing(14);
    page->addWidget(Kit::divider());
    page->addSpacing(24);
    page->addLayout(panels, 1);
    page->addSpacing(20);
    page->addWidget(bottom);
}

QWidget* CaseArchivesScreen::buildCarouselPanel()
{
    Panel* panel = new Panel;
    carousel = new CaseCarousel;

    openButton = Kit::button("OPEN CASE", "primary");
    nextButton = Kit::button("NEXT CASE  ▶", "secondary");
    openButton->setMinimumWidth(110);
    nextButton->setMinimumWidth(120);
    counter = Kit::label(QString(), Kit::Text::LabelMd, "muted");
    connect(openButton, &QPushButton::clicked, this, [this]() { openCurrent(); });
    connect(nextButton, &QPushButton::clicked, this, [this]() { showNext(); });

    QHBoxLayout* actions = new QHBoxLayout;
    actions->setSpacing(8);
    actions->addWidget(openButton);
    actions->addWidget(nextButton);
    actions->addStretch();
    actions->addWidget(counter);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);
    layout->addWidget(carousel, 1);
    layout->addWidget(Kit::divider());
    layout->addLayout(actions);
    return panel;
}

QWidget* CaseArchivesScreen::buildRecordsPanel()
{
    Panel* panel = new Panel;
    panel->setFixedWidth(400);

    QWidget* records = new QWidget;
    search = Kit::searchField("Search by Case ID");
    QPushButton* addButton = Kit::button("ADD CASE", "primary");
    updateButton = Kit::button("UPDATE CASE", "secondary");
    deleteButton = Kit::button("DELETE CASE", "danger");
    connect(search, &QLineEdit::returnPressed, this, [this]() { searchCase(); });
    connect(addButton, &QPushButton::clicked, this, [this]() { startForm(true); });
    connect(updateButton, &QPushButton::clicked, this, [this]() { startForm(false); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteCurrent(); });

    QVBoxLayout* recordsLayout = new QVBoxLayout(records);
    recordsLayout->setContentsMargins(0, 0, 0, 0);
    recordsLayout->setSpacing(8);
    recordsLayout->addWidget(new BrushBanner("ARCHIVE RECORDS"));
    recordsLayout->addSpacing(16);
    recordsLayout->addWidget(search);
    recordsLayout->addSpacing(16);
    recordsLayout->addWidget(addButton);
    recordsLayout->addWidget(updateButton);
    recordsLayout->addWidget(deleteButton);
    recordsLayout->addStretch();

    sidePages = new QStackedWidget;
    sidePages->addWidget(records);
    sidePages->addWidget(buildFormPage());

    status = new StatusLine(true);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);
    layout->addWidget(sidePages, 1);
    layout->addWidget(status);
    return panel;
}

QWidget* CaseArchivesScreen::buildFormPage()
{
    QWidget* page = new QWidget;
    formBanner = new BrushBanner;

    idField = Kit::formField("e.g. C004");
    titleField = Kit::formField("Case title");
    locationField = Kit::formField("Place");
    timeField = Kit::formField("e.g. 9:30 PM");
    summaryField = new QPlainTextEdit;
    summaryField->setProperty("field", "form");
    summaryField->setFont(Kit::font(Kit::Text::BodySm));
    summaryField->setPlaceholderText("Short summary of the case...");
    summaryField->setFixedHeight(72);
    summaryField->setTabChangesFocus(true);

    QWidget* levels = new QWidget;
    QHBoxLayout* levelRow = new QHBoxLayout(levels);
    levelRow->setContentsMargins(0, 2, 0, 2);
    levelRow->setSpacing(4);
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        levelButtons[i] = Kit::button(QString(LEVELS[i]).toUpper(), "choice", Kit::Text::LabelSm);
        levelButtons[i]->setCheckable(true);
        levelButtons[i]->setMinimumHeight(28);
        connect(levelButtons[i], &QPushButton::clicked, this, [this, i]() { chooseLevel(i); });
        levelRow->addWidget(levelButtons[i]);
    }
    levelRow->addStretch();

    Panel* box = new Panel("inset");
    QGridLayout* grid = new QGridLayout(box);
    grid->setContentsMargins(16, 16, 16, 16);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(14);
    grid->addWidget(fieldBlock("CASE ID *", idField), 0, 0);
    grid->addWidget(fieldBlock("DIFFICULTY", levels), 0, 1);
    grid->addWidget(fieldBlock("TITLE *", titleField), 1, 0, 1, 2);
    grid->addWidget(fieldBlock("LOCATION", locationField), 2, 0);
    grid->addWidget(fieldBlock("TIME", timeField), 2, 1);
    grid->addWidget(fieldBlock("SUMMARY", summaryField), 3, 0, 1, 2);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    formError = Kit::label(QString(), Kit::Text::LabelSm, "error");
    formError->setWordWrap(true);

    QPushButton* cancel = Kit::button("CANCEL", "secondary");
    QPushButton* save = Kit::button("SAVE", "primary");
    connect(cancel, &QPushButton::clicked, this, [this]() {
        closeForm();
        status->showDone("Changes discarded.");
    });
    connect(save, &QPushButton::clicked, this, [this]() { saveForm(); });
    connect(idField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });
    connect(titleField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(save);

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(formBanner);
    layout->addWidget(box);
    layout->addWidget(formError);
    layout->addLayout(buttons);
    layout->addStretch();
    return page;
}

void CaseArchivesScreen::refresh()
{
    closeForm();
    search->clear();
    showCarousel();
    int total = manager.cases().count();
    status->showDone(QString("%1 case nodes linked in a circle.").arg(total));
    BaseScreen::refresh();
}

void CaseArchivesScreen::goBack()
{
    if (sidePages->currentIndex() == 1) {
        closeForm();
        status->showDone("Changes discarded.");
        return;
    }
    BaseScreen::goBack();
}

int CaseArchivesScreen::currentIndex() const
{
    CaseRecord current;
    if (!manager.cases().current(current)) {
        return -1;
    }
    int total = manager.cases().count();
    for (int i = 0; i < total; ++i) {
        CaseRecord record;
        if (manager.cases().getAt(i, record) && record.caseId == current.caseId) {
            return i;
        }
    }
    return -1;
}

bool CaseArchivesScreen::currentRecord(CaseRecord& record) const
{
    return manager.cases().current(record);
}

void CaseArchivesScreen::showCarousel()
{
    const CaseList& list = manager.cases();
    int total = list.count();
    int index = currentIndex();
    CaseRecord current;

    bool hasCases = total > 0 && index >= 0 && list.current(current);
    openButton->setEnabled(hasCases);
    nextButton->setEnabled(total > 1);
    updateButton->setEnabled(hasCases);
    deleteButton->setEnabled(hasCases);

    if (!hasCases) {
        carousel->mainCard->setEmpty("NO CASES IN THE ARCHIVE");
        carousel->previousCard->hide();
        carousel->nextCard->hide();
        counter->setText("The archive is empty.");
        carousel->placeCards();
        return;
    }

    carousel->mainCard->setCase(current);
    bool showSides = total > 1;
    carousel->previousCard->setVisible(showSides);
    carousel->nextCard->setVisible(showSides);
    if (showSides) {
        CaseRecord before;
        CaseRecord after;
        list.getAt((index - 1 + total) % total, before);
        list.getAt((index + 1) % total, after);
        carousel->previousCard->setCase(before);
        carousel->nextCard->setCase(after);
    }
    counter->setText(QString("Case %1 of %2 · after the last case comes the first").arg(index + 1).arg(total));
    carousel->placeCards();
}

bool CaseArchivesScreen::walkTo(const std::string& caseId)
{
    if (!manager.cases().exists(caseId)) {
        return false;
    }
    int total = manager.cases().count();
    CaseRecord current;
    for (int step = 0; step <= total; ++step) {
        if (manager.cases().current(current) && current.caseId == caseId) {
            return true;
        }
        manager.nextCase();
    }
    return false;
}

void CaseArchivesScreen::openCurrent()
{
    CaseRecord record;
    if (!currentRecord(record)) {
        status->showError("No case selected.");
        return;
    }
    Result result = manager.openCase(record.caseId);
    if (!result.success) {
        status->showError(Kit::qs(result.message));
        return;
    }
    emit notify(Kit::qs(result.message), Notice::Done);
    emit navigateTo(ScreenId::CaseIntro);
}

void CaseArchivesScreen::showNext()
{
    if (!manager.nextCase()) {
        status->showError("There is no next case.");
        return;
    }
    showCarousel();
    CaseRecord record;
    if (currentRecord(record)) {
        status->showDone("Moved to " + Kit::qs(record.caseId) + ".");
    }
}

void CaseArchivesScreen::searchCase()
{
    std::string caseId = Kit::ss(search->text());
    if (caseId.empty()) {
        status->showError("Please enter a case ID.");
        return;
    }
    if (!walkTo(caseId)) {
        status->showError("Case not found.");
        return;
    }
    showCarousel();
    status->showDone("Loaded " + Kit::qs(caseId) + ".");
}

void CaseArchivesScreen::startForm(bool addMode)
{
    adding = addMode;
    formError->clear();
    idField->setProperty("error", false);
    Kit::repolish(idField);

    if (adding) {
        editingId.clear();
        formBanner->setText("ADD CASE - NEW RECORD");
        idField->clear();
        idField->setReadOnly(false);
        titleField->clear();
        locationField->clear();
        timeField->clear();
        summaryField->clear();
        chooseLevel(0);
        idField->setFocus();
        status->showDone("Fill in the new case details.");
    } else {
        CaseRecord record;
        if (!currentRecord(record)) {
            status->showError("No case selected.");
            return;
        }
        editingId = record.caseId;
        formBanner->setText("UPDATE CASE - " + Kit::qs(record.caseId));
        idField->setText(Kit::qs(record.caseId));
        idField->setReadOnly(true);
        titleField->setText(Kit::qs(record.title));
        locationField->setText(Kit::qs(record.location));
        timeField->setText(Kit::qs(record.incidentTime));
        summaryField->setPlainText(Kit::qs(record.summary));
        chooseLevel(0);
        for (int i = 0; i < LEVEL_COUNT; ++i) {
            if (record.difficulty == LEVELS[i]) {
                chooseLevel(i);
            }
        }
        titleField->setFocus();
        status->showDone("Editing " + Kit::qs(record.caseId) + ".");
    }
    sidePages->setCurrentIndex(1);
}

void CaseArchivesScreen::saveForm()
{
    CaseRecord record;
    record.caseId = adding ? Kit::ss(idField->text()) : editingId;
    record.title = Kit::ss(titleField->text());
    record.summary = Kit::ss(summaryField->toPlainText().simplified());
    record.location = Kit::ss(locationField->text());
    record.incidentTime = Kit::ss(timeField->text());
    record.difficulty = Kit::ss(chosenLevel());

    Result result;
    if (adding) {
        result = manager.addCase(record);
    } else {
        CaseRecord old;
        if (manager.cases().searchCase(editingId, old)) {
            record.status = old.status;
        }
        result = manager.updateCase(editingId, record);
    }

    if (!result.success) {
        QString message = Kit::qs(result.message);
        formError->setText(message);
        bool idProblem = message.contains("ID");
        idField->setProperty("error", idProblem);
        Kit::repolish(idField);
        status->showError("Validation failed: " + message);
        return;
    }

    std::string savedId = record.caseId;
    closeForm();
    walkTo(savedId);
    showCarousel();
    status->showDone(Kit::qs(result.message));
}

void CaseArchivesScreen::closeForm()
{
    sidePages->setCurrentIndex(0);
    formError->clear();
}

void CaseArchivesScreen::deleteCurrent()
{
    CaseRecord record;
    if (!currentRecord(record)) {
        status->showError("No case selected.");
        return;
    }
    QString id = Kit::qs(record.caseId);
    bool sure = ConfirmDialog::ask(this, "Delete case file",
                                   "Delete " + id + " and all its people and evidence? This cannot be undone.",
                                   "Delete");
    if (!sure) {
        status->showDone("Delete cancelled.");
        return;
    }
    Result result = manager.deleteCase(record.caseId);
    showCarousel();
    status->showResult(result.success, Kit::qs(result.message));
}

void CaseArchivesScreen::chooseLevel(int index)
{
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        levelButtons[i]->setChecked(i == index);
    }
}

QString CaseArchivesScreen::chosenLevel() const
{
    for (int i = 0; i < LEVEL_COUNT; ++i) {
        if (levelButtons[i]->isChecked()) {
            return LEVELS[i];
        }
    }
    return LEVELS[0];
}
