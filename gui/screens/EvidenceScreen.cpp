#include "screens/EvidenceScreen.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/CaseHeader.h"
#include "widgets/ConfirmDialog.h"
#include "widgets/Panel.h"
#include "widgets/RecordRow.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

namespace
{
    QWidget* detailField(const QString& caption, QLabel* value, bool underline)
    {
        QWidget* block = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(block);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);
        layout->addWidget(Kit::label(caption, Kit::Text::LabelSm, "muted"));
        layout->addWidget(value);
        if (underline) {
            layout->addSpacing(6);
            layout->addWidget(Kit::divider());
        }
        return block;
    }

    QWidget* formBlock(QLabel* caption, QWidget* field, QWidget* error = nullptr)
    {
        QWidget* block = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(block);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);
        layout->addWidget(caption);
        layout->addWidget(field);
        if (error != nullptr) {
            layout->addWidget(error);
        }
        return block;
    }

    QScrollArea* scrollable(QWidget* page)
    {
        QScrollArea* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setWidget(page);
        return scroll;
    }

    char16_t categoryIcon(const std::string& category)
    {
        QString name = Kit::qs(category).toLower();
        if (name == "physical") {
            return Kit::Icon::Fingerprint;
        }
        if (name == "document") {
            return Kit::Icon::Description;
        }
        if (name == "digital") {
            return Kit::Icon::Videocam;
        }
        return Kit::Icon::Label;
    }

    QPushButton* smallToggle(const QString& text)
    {
        QPushButton* button = Kit::button(text, "filter", Kit::Text::LabelSm);
        button->setCheckable(true);
        button->setMinimumHeight(28);
        return button;
    }
}

EvidenceScreen::EvidenceScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      adding(true),
      searchByTitle(false),
      alphabetical(false)
{
    setBackTarget(ScreenId::InvestigationRoom);

    header = new CaseHeader(manager, ScreenId::Evidence);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("EVIDENCE", Kit::Text::Display);
    subtitle = Kit::label(QString(), Kit::Text::Title, "muted");
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    QHBoxLayout* panels = new QHBoxLayout;
    panels->setSpacing(24);
    panels->addWidget(buildListPanel(), 4);
    panels->addWidget(buildDetailPanel(), 8);

    bottom = new BottomBar(true);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });
    connect(bottom, &BottomBar::undoClicked, this, [this]() { performUndo(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 22, 32, 14);
    page->setSpacing(18);
    page->addWidget(header);
    page->addLayout(titleBlock);
    page->addLayout(panels, 1);
    page->addWidget(bottom);
}

QWidget* EvidenceScreen::buildListPanel()
{
    Panel* panel = new Panel;

    search = Kit::searchField("Search by evidence ID");
    connect(search, &QLineEdit::returnPressed, this, [this]() { searchEvidence(); });
    byIdButton = smallToggle("BY ID");
    byTitleButton = smallToggle("BY TITLE");
    byIdButton->setMinimumHeight(38);
    byTitleButton->setMinimumHeight(38);
    connect(byIdButton, &QPushButton::clicked, this, [this]() { setSearchByTitle(false); });
    connect(byTitleButton, &QPushButton::clicked, this, [this]() { setSearchByTitle(true); });

    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->setSpacing(4);
    searchRow->addWidget(search, 1);
    searchRow->addWidget(byIdButton);
    searchRow->addWidget(byTitleButton);

    foundOrderButton = smallToggle("FOUND ORDER");
    alphabetButton = smallToggle("A-Z");
    connect(foundOrderButton, &QPushButton::clicked, this, [this]() { setAlphabetical(false); });
    connect(alphabetButton, &QPushButton::clicked, this, [this]() { setAlphabetical(true); });
    QHBoxLayout* orderRow = new QHBoxLayout;
    orderRow->setSpacing(4);
    orderRow->addWidget(Kit::label("ORDER", Kit::Text::LabelSm, "muted"));
    orderRow->addStretch();
    orderRow->addWidget(foundOrderButton);
    orderRow->addWidget(alphabetButton);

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

    Panel* empty = new Panel("inset");
    QVBoxLayout* emptyLayout = new QVBoxLayout(empty);
    emptyLayout->addStretch();
    emptyLayout->addWidget(Kit::icon(Kit::Icon::Inventory, 28, "muted"), 0, Qt::AlignHCenter);
    QLabel* emptyText = Kit::label("No evidence in this case yet.", Kit::Text::BodySm, "muted");
    emptyText->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(emptyText);
    emptyLayout->addStretch();

    listPages = new QStackedWidget;
    listPages->addWidget(scroll);
    listPages->addWidget(empty);

    addButton = Kit::button("ADD EVIDENCE", "primary");
    updateButton = Kit::button("UPDATE", "secondary");
    deleteButton = Kit::button("DELETE", "danger");
    connect(addButton, &QPushButton::clicked, this, [this]() { startForm(true); });
    connect(updateButton, &QPushButton::clicked, this, [this]() { startForm(false); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteSelected(); });
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addWidget(addButton);
    buttons->addWidget(updateButton);
    buttons->addWidget(deleteButton);

    listStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);
    layout->addLayout(searchRow);
    layout->addLayout(orderRow);
    layout->addWidget(Kit::divider());
    layout->addWidget(listPages, 1);
    layout->addLayout(buttons);
    layout->addWidget(listStatus);
    return panel;
}

QWidget* EvidenceScreen::buildDetailPanel()
{
    Panel* panel = new Panel;

    detailPages = new QStackedWidget;
    detailPages->addWidget(scrollable(buildDetailPage()));
    detailPages->addWidget(scrollable(buildFormPage()));

    previousButton = Kit::button(QString(QChar(0x25C0)) + "  PREVIOUS", "secondary", Kit::Text::LabelLg);
    nextButton = Kit::button("NEXT  " + QString(QChar(0x25B6)), "secondary", Kit::Text::LabelLg);
    previousButton->setMinimumWidth(130);
    nextButton->setMinimumWidth(110);
    connect(previousButton, &QPushButton::clicked, this, [this]() { step(false); });
    connect(nextButton, &QPushButton::clicked, this, [this]() { step(true); });
    counter = Kit::label("0 / 0", Kit::Text::LabelLg);
    QFont counterFont = counter->font();
    counterFont.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
    counter->setFont(counterFont);
    counter->setAlignment(Qt::AlignCenter);

    QHBoxLayout* navigation = new QHBoxLayout;
    navigation->addWidget(previousButton);
    navigation->addStretch();
    navigation->addWidget(counter);
    navigation->addStretch();
    navigation->addWidget(nextButton);

    detailStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(16);
    layout->addWidget(detailPages, 1);
    layout->addLayout(navigation);
    layout->addWidget(detailStatus);
    return panel;
}

QWidget* EvidenceScreen::buildDetailPage()
{
    QWidget* page = new QWidget;
    detailBanner = new BrushBanner;

    idValue = Kit::label(QString(), Kit::Text::BodyMd);
    caseValue = Kit::label(QString(), Kit::Text::BodyMd);
    titleValue = Kit::label(QString(), Kit::Text::BodyMd);
    categoryValue = Kit::label(QString(), Kit::Text::BodyMd);
    foundValue = Kit::label(QString(), Kit::Text::BodyMd);
    descriptionValue = Kit::paragraph(QString(), Kit::Text::BodyMd);

    QGridLayout* fields = new QGridLayout;
    fields->setContentsMargins(8, 0, 8, 0);
    fields->setHorizontalSpacing(32);
    fields->setVerticalSpacing(16);
    fields->addWidget(detailField("EVIDENCE ID", idValue, true), 0, 0);
    fields->addWidget(detailField("CASE ID", caseValue, true), 0, 1);
    fields->addWidget(detailField("TITLE", titleValue, true), 1, 0);
    fields->addWidget(detailField("CATEGORY", categoryValue, true), 1, 1);
    fields->addWidget(detailField("FOUND AT", foundValue, true), 2, 0, 1, 2);
    fields->addWidget(detailField("DESCRIPTION", descriptionValue, false), 3, 0, 1, 2);
    fields->setColumnStretch(0, 1);
    fields->setColumnStretch(1, 1);

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(20);
    layout->addWidget(detailBanner);
    layout->addLayout(fields);
    layout->addStretch();
    return page;
}

QWidget* EvidenceScreen::buildFormPage()
{
    QWidget* page = new QWidget;
    formBanner = new BrushBanner;

    idCaption = Kit::label("EVIDENCE ID *", Kit::Text::LabelSm, "muted");
    idField = Kit::formField("e.g. E006");
    idError = Kit::label(QString(), Kit::Text::LabelSm, "error");
    idError->setWordWrap(true);
    idErrorRow = new QWidget;
    QHBoxLayout* errorLayout = new QHBoxLayout(idErrorRow);
    errorLayout->setContentsMargins(0, 2, 0, 0);
    errorLayout->setSpacing(6);
    errorLayout->addWidget(Kit::icon(Kit::Icon::Error, 13, "error"), 0, Qt::AlignTop);
    errorLayout->addWidget(idError, 1);
    idErrorRow->hide();
    formCaseValue = Kit::label(QString(), Kit::Text::BodyMd, "muted");
    formCaseValue->setMinimumHeight(34);
    titleCaption = Kit::label("TITLE *", Kit::Text::LabelSm, "muted");
    titleField = Kit::formField("e.g. Glove");
    categoryField = Kit::formField("Physical, Document or Digital");
    foundField = Kit::formField("e.g. Garden");
    descriptionField = new QPlainTextEdit;
    descriptionField->setProperty("field", "form");
    descriptionField->setFont(Kit::font(Kit::Text::BodyMd));
    descriptionField->setPlaceholderText("Enter description...");
    descriptionField->setFixedHeight(70);
    descriptionField->setTabChangesFocus(true);

    Panel* box = new Panel("inset");
    QGridLayout* grid = new QGridLayout(box);
    grid->setContentsMargins(20, 18, 20, 20);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(18);
    grid->addWidget(formBlock(idCaption, idField, idErrorRow), 0, 0, Qt::AlignTop);
    grid->addWidget(formBlock(Kit::label("CASE ID", Kit::Text::LabelSm, "muted"), formCaseValue), 0, 1, Qt::AlignTop);
    grid->addWidget(formBlock(titleCaption, titleField), 1, 0);
    grid->addWidget(formBlock(Kit::label("CATEGORY", Kit::Text::LabelSm, "muted"), categoryField), 1, 1);
    grid->addWidget(formBlock(Kit::label("FOUND AT", Kit::Text::LabelSm, "muted"), foundField), 2, 0, 1, 2);
    grid->addWidget(formBlock(Kit::label("DESCRIPTION", Kit::Text::LabelSm, "muted"), descriptionField), 3, 0, 1, 2);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    QPushButton* cancel = Kit::button("CANCEL", "secondary");
    QPushButton* save = Kit::button("SAVE", "primary");
    cancel->setMinimumWidth(90);
    save->setMinimumWidth(90);
    connect(cancel, &QPushButton::clicked, this, [this]() {
        closeForm();
        showDetail();
        listStatus->showDone(countText());
        detailStatus->showDone("Changes discarded.");
    });
    connect(save, &QPushButton::clicked, this, [this]() { saveForm(); });
    connect(idField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });
    connect(titleField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });
    connect(categoryField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });
    connect(foundField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(save);

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);
    layout->addWidget(formBanner);
    layout->addWidget(box);
    layout->addLayout(buttons);
    layout->addStretch();
    return page;
}

bool EvidenceScreen::showsUndo() const
{
    return true;
}

QString EvidenceScreen::countText() const
{
    return QString("%1 evidence nodes linked.").arg(manager.evidence().count(manager.openCaseId()));
}

void EvidenceScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());
}

void EvidenceScreen::refresh()
{
    closeForm();
    search->clear();

    bool open = manager.hasOpenCase();
    subtitle->setText(open ? QString("CASE FILE %1 · DOUBLY LINKED LIST").arg(Kit::digitsOf(manager.openCaseId()))
                           : QString("NO CASE OPEN · DOUBLY LINKED LIST"));
    addButton->setEnabled(open);
    search->setEnabled(open);
    setSearchByTitle(searchByTitle);
    foundOrderButton->setChecked(!alphabetical);
    alphabetButton->setChecked(alphabetical);

    Evidence current;
    if (open && !manager.evidence().current(current)) {
        manager.firstEvidence();
    } else if (open && current.caseId != manager.openCaseId()) {
        manager.firstEvidence();
    }

    rebuildRows();
    showDetail();
    syncChrome();

    if (open) {
        listStatus->showDone(countText());
        detailStatus->showDone(manager.evidence().count(manager.openCaseId()) > 0
                                   ? QString("Use Previous and Next to walk the list.")
                                   : QString("Select ADD EVIDENCE to record the first item."));
    } else {
        listStatus->showError("Open a case first.");
        detailStatus->showError("No case is open.");
    }
    BaseScreen::refresh();
}

void EvidenceScreen::goBack()
{
    if (detailPages->currentIndex() == 1) {
        closeForm();
        showDetail();
        listStatus->showDone(countText());
        detailStatus->showDone("Changes discarded.");
        return;
    }
    BaseScreen::goBack();
}

void EvidenceScreen::rebuildRows()
{
    while (rowsLayout->count() > 1) {
        QLayoutItem* item = rowsLayout->takeAt(0);
        delete item->widget();
        delete item;
    }

    std::string caseId = manager.openCaseId();
    int total = manager.evidence().count(caseId);
    for (int i = 0; i < total; ++i) {
        Evidence item;
        bool found = false;
        if (alphabetical) {
            std::string title;
            std::string evidenceId;
            found = manager.evidenceIndex().inorderAt(i, title, evidenceId)
                && manager.evidence().searchEvidence(caseId, evidenceId, item);
        } else {
            found = manager.evidence().getAt(caseId, i, item);
        }
        if (!found) {
            continue;
        }
        RecordRow* row = new RecordRow(QString("%1 · %2").arg(Kit::qs(item.evidenceId), Kit::qs(item.title)), QString());
        row->setGlyph(categoryIcon(item.category));
        row->setProperty("recordId", Kit::qs(item.evidenceId));
        std::string id = item.evidenceId;
        connect(row, &QAbstractButton::clicked, this, [this, id]() {
            if (detailPages->currentIndex() == 1) {
                closeForm();
            }
            selectEvidence(id);
            detailStatus->showDone(QString("Cursor moved to node %1.").arg(manager.evidence().cursorIndex(manager.openCaseId()) + 1));
        });
        rowsLayout->insertWidget(rowsLayout->count() - 1, row);
    }

    listPages->setCurrentIndex(total > 0 || !manager.hasOpenCase() ? 0 : 1);
    markRows();
}

void EvidenceScreen::markRows()
{
    Evidence current;
    bool has = manager.evidence().current(current) && current.caseId == manager.openCaseId();
    for (int i = 0; i < rowsLayout->count(); ++i) {
        RecordRow* row = dynamic_cast<RecordRow*>(rowsLayout->itemAt(i)->widget());
        if (row != nullptr) {
            row->setCurrent(has && row->property("recordId").toString() == Kit::qs(current.evidenceId));
        }
    }
    updateButton->setEnabled(has);
    deleteButton->setEnabled(has);
}

bool EvidenceScreen::moveCursorTo(const std::string& evidenceId)
{
    if (!manager.firstEvidence()) {
        return false;
    }
    Evidence current;
    while (manager.evidence().current(current)) {
        if (current.evidenceId == evidenceId) {
            return true;
        }
        if (!manager.nextEvidence()) {
            break;
        }
    }
    manager.firstEvidence();
    return false;
}

void EvidenceScreen::selectEvidence(const std::string& evidenceId)
{
    moveCursorTo(evidenceId);
    markRows();
    showDetail();
}

void EvidenceScreen::showDetail()
{
    detailPages->setCurrentIndex(0);
    Evidence item;
    bool has = manager.hasOpenCase() && manager.evidence().current(item) && item.caseId == manager.openCaseId();
    if (!has) {
        detailBanner->setText(manager.hasOpenCase() ? "NO EVIDENCE SELECTED" : "NO CASE OPEN");
        idValue->setText("-");
        caseValue->setText(manager.hasOpenCase() ? Kit::qs(manager.openCaseId()) : "-");
        titleValue->setText("-");
        categoryValue->setText("-");
        foundValue->setText("-");
        Kit::setParagraph(descriptionValue, "Add evidence or pick an item from the list.", Kit::Text::BodyMd);
    } else {
        detailBanner->setText(QString("%1 - %2").arg(Kit::qs(item.evidenceId), Kit::qs(item.title).toUpper()));
        idValue->setText(Kit::qs(item.evidenceId));
        caseValue->setText(Kit::qs(item.caseId));
        titleValue->setText(Kit::qs(item.title));
        categoryValue->setText(item.category.empty() ? QString("-") : Kit::qs(item.category));
        foundValue->setText(item.foundAt.empty() ? QString("-") : Kit::qs(item.foundAt));
        QString description = item.description.empty() ? QString("No description.") : "\"" + Kit::qs(item.description) + "\"";
        Kit::setParagraph(descriptionValue, description, Kit::Text::BodyMd);
    }
    updateNavigation();
}

void EvidenceScreen::updateNavigation()
{
    std::string caseId = manager.openCaseId();
    int total = manager.evidence().count(caseId);
    Evidence item;
    bool has = manager.hasOpenCase() && manager.evidence().current(item) && item.caseId == caseId;
    int position = has ? manager.evidence().cursorIndex(caseId) + 1 : 0;
    counter->setText(QString("%1 / %2").arg(position).arg(total));
    previousButton->setEnabled(has && manager.evidence().hasPrevious(caseId));
    nextButton->setEnabled(has && manager.evidence().hasNext(caseId));
}

void EvidenceScreen::step(bool forward)
{
    if (detailPages->currentIndex() == 1) {
        closeForm();
    }
    bool moved = forward ? manager.nextEvidence() : manager.previousEvidence();
    if (!moved) {
        detailStatus->showError(forward ? "This is the last evidence node." : "This is the first evidence node.");
        updateNavigation();
        return;
    }
    markRows();
    showDetail();
    detailStatus->showDone(forward ? "Moved to the next node (next pointer)." : "Moved to the previous node (prev pointer).");
}

void EvidenceScreen::setSearchByTitle(bool byTitle)
{
    searchByTitle = byTitle;
    byIdButton->setChecked(!byTitle);
    byTitleButton->setChecked(byTitle);
    search->setPlaceholderText(byTitle ? "Search by title" : "Search by evidence ID");
}

void EvidenceScreen::setAlphabetical(bool value)
{
    alphabetical = value;
    foundOrderButton->setChecked(!value);
    alphabetButton->setChecked(value);
    rebuildRows();
    if (manager.hasOpenCase()) {
        listStatus->showDone(value ? "A-Z order from the BST in-order traversal." : "Found order from the doubly linked list.");
    }
}

void EvidenceScreen::searchEvidence()
{
    QString text = search->text().trimmed();
    if (text.isEmpty()) {
        listStatus->showError(searchByTitle ? "Please enter a title." : "Please enter an evidence ID.");
        return;
    }

    Evidence item;
    bool found = false;
    if (searchByTitle) {
        found = manager.findEvidenceByTitle(Kit::ss(text), item);
    } else {
        found = manager.evidence().searchEvidence(manager.openCaseId(), Kit::ss(text), item);
    }
    if (!found) {
        listStatus->showError("Evidence not found.");
        return;
    }
    if (detailPages->currentIndex() == 1) {
        closeForm();
    }
    selectEvidence(item.evidenceId);
    int position = manager.evidence().cursorIndex(manager.openCaseId()) + 1;
    if (searchByTitle) {
        listStatus->showDone(QString("BST search found %1 (node %2).").arg(Kit::qs(item.evidenceId)).arg(position));
    } else {
        listStatus->showDone(QString("Found %1 at node %2.").arg(Kit::qs(item.evidenceId)).arg(position));
    }
}

void EvidenceScreen::markFieldError(QLineEdit* field, QLabel* caption, bool error)
{
    field->setProperty("error", error);
    Kit::repolish(field);
    Kit::setTone(caption, error ? "error" : "muted");
}

void EvidenceScreen::startForm(bool addMode)
{
    if (!manager.hasOpenCase()) {
        listStatus->showError("Open a case first.");
        return;
    }

    adding = addMode;
    idErrorRow->hide();
    markFieldError(idField, idCaption, false);
    markFieldError(titleField, titleCaption, false);
    formCaseValue->setText(Kit::qs(manager.openCaseId()));

    if (adding) {
        editingId.clear();
        formBanner->setText("ADD EVIDENCE - NEW RECORD");
        idField->clear();
        idField->setReadOnly(false);
        titleField->clear();
        categoryField->clear();
        foundField->clear();
        descriptionField->clear();
        idField->setFocus();
        listStatus->showDone("Fill in the new evidence details.");
    } else {
        Evidence item;
        if (!manager.evidence().current(item) || item.caseId != manager.openCaseId()) {
            listStatus->showError("Select an evidence item first.");
            return;
        }
        editingId = item.evidenceId;
        formBanner->setText("UPDATE EVIDENCE - " + Kit::qs(item.evidenceId));
        idField->setText(Kit::qs(item.evidenceId));
        idField->setReadOnly(true);
        titleField->setText(Kit::qs(item.title));
        categoryField->setText(Kit::qs(item.category));
        foundField->setText(Kit::qs(item.foundAt));
        descriptionField->setPlainText(Kit::qs(item.description));
        titleField->setFocus();
        listStatus->showDone("Editing " + Kit::qs(item.evidenceId) + ".");
    }
    detailStatus->showDone(adding ? "New record ready." : "Change the fields, then save.");
    detailPages->setCurrentIndex(1);
}

void EvidenceScreen::saveForm()
{
    Evidence item;
    item.evidenceId = adding ? Kit::ss(idField->text()) : editingId;
    item.title = Kit::ss(titleField->text());
    item.category = Kit::ss(categoryField->text());
    item.foundAt = Kit::ss(foundField->text());
    item.description = Kit::ss(descriptionField->toPlainText().simplified());

    Result result = adding ? manager.addEvidence(item) : manager.updateEvidence(editingId, item);

    markFieldError(idField, idCaption, false);
    markFieldError(titleField, titleCaption, false);
    idErrorRow->hide();

    if (!result.success) {
        QString message = Kit::qs(result.message);
        QString reason = message;
        if (message.contains("ID")) {
            markFieldError(idField, idCaption, true);
            idError->setText(message);
            idErrorRow->show();
            if (Kit::ss(idField->text()).empty()) {
                reason = "Evidence ID required.";
            } else if (message.contains("already")) {
                reason = "Duplicate Evidence ID.";
            }
            idField->setFocus();
        } else if (message.contains("title")) {
            markFieldError(titleField, titleCaption, true);
            reason = "Title required.";
            titleField->setFocus();
        }
        detailStatus->showError("Validation failed: " + reason);
        return;
    }

    std::string savedId = item.evidenceId;
    closeForm();
    rebuildRows();
    selectEvidence(savedId);
    syncChrome();
    listStatus->showDone(countText());
    detailStatus->showDone(Kit::qs(result.message));
}

void EvidenceScreen::closeForm()
{
    detailPages->setCurrentIndex(0);
    idErrorRow->hide();
}

void EvidenceScreen::deleteSelected()
{
    Evidence item;
    std::string caseId = manager.openCaseId();
    if (!manager.evidence().current(item) || item.caseId != caseId) {
        listStatus->showError("Select an evidence item first.");
        return;
    }

    QString what = Kit::qs(item.evidenceId) + " " + Kit::qs(item.title);
    bool sure = ConfirmDialog::ask(this, "Confirm deletion",
                                   "Delete " + what + "? You can undo this with Ctrl+Z.", "Delete");
    if (!sure) {
        detailStatus->showDone("Delete cancelled.");
        return;
    }

    int position = manager.evidence().indexOf(caseId, item.evidenceId);
    Result result = manager.deleteEvidence(item.evidenceId);
    if (!result.success) {
        detailStatus->showError(Kit::qs(result.message));
        return;
    }

    int total = manager.evidence().count(caseId);
    Evidence next;
    closeForm();
    if (total > 0 && manager.evidence().getAt(caseId, position < total ? position : total - 1, next)) {
        moveCursorTo(next.evidenceId);
    }
    rebuildRows();
    showDetail();
    syncChrome();
    listStatus->showDone(countText());
    detailStatus->showDone("Deleted " + what + ".");
}

void EvidenceScreen::undoFinished(const QString& label, const Result& result)
{
    syncChrome();
    if (!result.success) {
        detailStatus->showError(Kit::qs(result.message));
        return;
    }

    std::string id = Kit::ss(label.section(' ', 1, 1));
    if (manager.evidence().exists(manager.openCaseId(), id)) {
        rebuildRows();
        selectEvidence(id);
    }
    listStatus->showDone(Kit::qs(result.message));
    detailStatus->showDone("Undone: " + label + ".");
}
