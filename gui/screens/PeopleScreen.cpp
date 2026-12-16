#include "screens/PeopleScreen.h"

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

    QPlainTextEdit* textArea(const QString& placeholder, int height)
    {
        QPlainTextEdit* area = new QPlainTextEdit;
        area->setProperty("field", "form");
        area->setFont(Kit::font(Kit::Text::BodyMd));
        area->setPlaceholderText(placeholder);
        area->setFixedHeight(height);
        area->setTabChangesFocus(true);
        return area;
    }
}

PeopleScreen::PeopleScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      adding(true)
{
    setBackTarget(ScreenId::InvestigationRoom);

    header = new CaseHeader(manager, ScreenId::People);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("PEOPLE", Kit::Text::Display);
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

QWidget* PeopleScreen::buildListPanel()
{
    Panel* panel = new Panel;

    search = Kit::searchField("Search by Person ID");
    connect(search, &QLineEdit::returnPressed, this, [this]() { searchPerson(); });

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

    addButton = Kit::button("ADD PERSON", "primary");
    updateButton = Kit::button("UPDATE", "secondary");
    deleteButton = Kit::button("DELETE", "danger");
    refreshButton = Kit::button("REFRESH", "secondary");
    connect(addButton, &QPushButton::clicked, this, [this]() { startForm(true); });
    connect(updateButton, &QPushButton::clicked, this, [this]() { startForm(false); });
    connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteSelected(); });
    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        closeForm();
        rebuildRows();
        showDetail();
        syncChrome();
        listStatus->showDone(peopleCountText());
    });

    QGridLayout* buttons = new QGridLayout;
    buttons->setSpacing(8);
    buttons->addWidget(addButton, 0, 0);
    buttons->addWidget(updateButton, 0, 1);
    buttons->addWidget(deleteButton, 1, 0);
    buttons->addWidget(refreshButton, 1, 1);

    listStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(16);
    layout->addWidget(search);
    layout->addWidget(scroll, 1);
    layout->addLayout(buttons);
    layout->addWidget(listStatus);
    return panel;
}

QWidget* PeopleScreen::buildDetailPanel()
{
    Panel* panel = new Panel;

    detailPages = new QStackedWidget;
    detailPages->addWidget(scrollable(buildDetailPage()));
    detailPages->addWidget(scrollable(buildFormPage()));

    detailStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(16);
    layout->addWidget(detailPages, 1);
    layout->addWidget(detailStatus);
    return panel;
}

QWidget* PeopleScreen::buildDetailPage()
{
    QWidget* page = new QWidget;
    detailBanner = new BrushBanner;

    QWidget* photoHolder = new QWidget;
    photoHolder->setFixedSize(205, 237);
    QFrame* photo = new QFrame(photoHolder);
    photo->setProperty("look", "photo");
    photo->setAttribute(Qt::WA_StyledBackground);
    photo->setGeometry(0, 8, 205, 229);
    QFrame* picture = new QFrame;
    picture->setProperty("look", "avatar");
    picture->setAttribute(Qt::WA_StyledBackground);
    QVBoxLayout* pictureLayout = new QVBoxLayout(picture);
    pictureLayout->setContentsMargins(0, 0, 0, 0);
    pictureLayout->addWidget(Kit::icon(Kit::Icon::Person, 104, "teal", true), 0, Qt::AlignCenter);
    photoCaption = Kit::label(QString(), Kit::Text::LabelSm, "muted");
    photoCaption->setAlignment(Qt::AlignCenter);
    QVBoxLayout* photoLayout = new QVBoxLayout(photo);
    photoLayout->setContentsMargins(15, 16, 15, 10);
    photoLayout->setSpacing(8);
    photoLayout->addWidget(picture, 1);
    photoLayout->addWidget(photoCaption);
    QLabel* clip = Kit::paperclip(photoHolder);
    clip->move(205 - 28, 0);
    clip->raise();

    idValue = Kit::label(QString(), Kit::Text::BodyMd);
    caseValue = Kit::label(QString(), Kit::Text::BodyMd);
    nameValue = Kit::label(QString(), Kit::Text::BodyMd);
    roleValue = Kit::label(QString(), Kit::Text::BodyMd);
    typeValue = Kit::label(QString(), Kit::Text::BodyMd);
    interviewedValue = Kit::label(QString(), Kit::Text::BodyMd);
    descriptionValue = Kit::paragraph(QString(), Kit::Text::BodyMd);

    QGridLayout* fields = new QGridLayout;
    fields->setHorizontalSpacing(24);
    fields->setVerticalSpacing(24);
    fields->addWidget(detailField("PERSON ID", idValue, true), 0, 0);
    fields->addWidget(detailField("CASE ID", caseValue, true), 0, 1);
    fields->addWidget(detailField("NAME", nameValue, true), 1, 0);
    fields->addWidget(detailField("ROLE", roleValue, true), 1, 1);
    fields->addWidget(detailField("TYPE", typeValue, true), 2, 0);
    fields->addWidget(detailField("INTERVIEWED", interviewedValue, true), 2, 1);
    fields->addWidget(detailField("DESCRIPTION", descriptionValue, false), 3, 0, 1, 2);
    fields->setColumnStretch(0, 1);
    fields->setColumnStretch(1, 1);

    QHBoxLayout* body = new QHBoxLayout;
    body->setContentsMargins(24, 0, 8, 0);
    body->setSpacing(36);
    body->addWidget(photoHolder, 0, Qt::AlignTop);
    body->addLayout(fields, 1);

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    layout->addWidget(detailBanner);
    layout->addLayout(body);
    layout->addStretch();
    return page;
}

QWidget* PeopleScreen::buildFormPage()
{
    QWidget* page = new QWidget;
    formBanner = new BrushBanner;

    idCaption = Kit::label("PERSON ID *", Kit::Text::LabelSm, "muted");
    idField = Kit::formField("e.g. P007");
    idError = Kit::label(QString(), Kit::Text::LabelSm, "error");
    idError->setWordWrap(true);
    idErrorRow = new QWidget;
    QHBoxLayout* errorLayout = new QHBoxLayout(idErrorRow);
    errorLayout->setContentsMargins(0, 2, 0, 0);
    errorLayout->setSpacing(6);
    errorLayout->addWidget(Kit::icon(Kit::Icon::Error, 13, "error"), 0, Qt::AlignTop);
    errorLayout->addWidget(idError, 1);
    idErrorRow->hide();
    nameCaption = Kit::label("NAME *", Kit::Text::LabelSm, "muted");
    nameField = Kit::formField("Full name");
    roleField = Kit::formField("e.g. Gardener");
    descriptionField = textArea("Short description...", 58);
    statementField = textArea("Enter recorded statement...", 58);

    suspectChoice = Kit::button("SUSPECT", "choice", Kit::Text::LabelSm);
    witnessChoice = Kit::button("WITNESS", "choice", Kit::Text::LabelSm);
    suspectChoice->setCheckable(true);
    witnessChoice->setCheckable(true);
    suspectChoice->setMinimumHeight(30);
    witnessChoice->setMinimumHeight(30);
    connect(suspectChoice, &QPushButton::clicked, this, [this]() { chooseType(true); });
    connect(witnessChoice, &QPushButton::clicked, this, [this]() { chooseType(false); });
    QWidget* types = new QWidget;
    QHBoxLayout* typeRow = new QHBoxLayout(types);
    typeRow->setContentsMargins(0, 2, 0, 2);
    typeRow->setSpacing(4);
    typeRow->addWidget(suspectChoice);
    typeRow->addWidget(witnessChoice);
    typeRow->addStretch();

    Panel* box = new Panel("inset");
    QGridLayout* grid = new QGridLayout(box);
    grid->setContentsMargins(20, 18, 20, 20);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(20);
    grid->addWidget(formBlock(idCaption, idField, idErrorRow), 0, 0, Qt::AlignTop);
    grid->addWidget(formBlock(Kit::label("TYPE", Kit::Text::LabelSm, "muted"), types), 0, 1, Qt::AlignTop);
    grid->addWidget(formBlock(nameCaption, nameField), 1, 0);
    grid->addWidget(formBlock(Kit::label("ROLE", Kit::Text::LabelSm, "muted"), roleField), 1, 1);
    grid->addWidget(formBlock(Kit::label("DESCRIPTION", Kit::Text::LabelSm, "muted"), descriptionField), 2, 0, 1, 2);
    grid->addWidget(formBlock(Kit::label("STATEMENT (WITNESSES ONLY)", Kit::Text::LabelSm, "muted"), statementField), 3, 0, 1, 2);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    QPushButton* cancel = Kit::button("CANCEL", "secondary");
    QPushButton* save = Kit::button("SAVE", "primary");
    cancel->setMinimumWidth(90);
    save->setMinimumWidth(90);
    connect(cancel, &QPushButton::clicked, this, [this]() {
        closeForm();
        listStatus->showDone(peopleCountText());
        detailStatus->showDone("Changes discarded.");
    });
    connect(save, &QPushButton::clicked, this, [this]() { saveForm(); });
    connect(idField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });
    connect(nameField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });
    connect(roleField, &QLineEdit::returnPressed, this, [this]() { saveForm(); });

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

bool PeopleScreen::showsUndo() const
{
    return true;
}

QString PeopleScreen::peopleCountText() const
{
    int total = manager.people().count(manager.openCaseId());
    return QString("%1 people nodes linked.").arg(total);
}

void PeopleScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());
}

void PeopleScreen::refresh()
{
    closeForm();
    search->clear();

    bool open = manager.hasOpenCase();
    subtitle->setText(open ? QString("CASE FILE %1 · SINGLY LINKED LIST").arg(Kit::digitsOf(manager.openCaseId()))
                           : QString("NO CASE OPEN · SINGLY LINKED LIST"));
    addButton->setEnabled(open);
    refreshButton->setEnabled(open);
    search->setEnabled(open);

    rebuildRows();
    showDetail();
    syncChrome();

    if (open) {
        listStatus->showDone(peopleCountText());
        detailStatus->showDone("Select a person to read the file.");
    } else {
        listStatus->showError("Open a case first.");
        detailStatus->showError("No case is open.");
    }
    BaseScreen::refresh();
}

void PeopleScreen::goBack()
{
    if (detailPages->currentIndex() == 1) {
        closeForm();
        listStatus->showDone(peopleCountText());
        detailStatus->showDone("Changes discarded.");
        return;
    }
    BaseScreen::goBack();
}

void PeopleScreen::rebuildRows()
{
    while (rowsLayout->count() > 1) {
        QLayoutItem* item = rowsLayout->takeAt(0);
        delete item->widget();
        delete item;
    }

    std::string caseId = manager.openCaseId();
    int total = manager.people().count(caseId);
    if (!manager.people().exists(caseId, selectedId)) {
        selectedId.clear();
    }

    for (int i = 0; i < total; ++i) {
        Person person;
        if (!manager.people().getAt(caseId, i, person)) {
            continue;
        }
        if (selectedId.empty()) {
            selectedId = person.personId;
        }
        RecordRow* row = new RecordRow(QString("%1 · %2").arg(Kit::qs(person.personId), Kit::qs(person.name)),
                                       Kit::qs(person.role).toUpper());
        row->setTag(person.type == "Suspect" ? "SUSPECT" : "WITNESS", person.type == "Suspect");
        row->setProperty("recordId", Kit::qs(person.personId));
        row->setCurrent(person.personId == selectedId);
        std::string id = person.personId;
        connect(row, &QAbstractButton::clicked, this, [this, id]() {
            if (detailPages->currentIndex() == 1) {
                closeForm();
            }
            selectPerson(id);
        });
        rowsLayout->insertWidget(rowsLayout->count() - 1, row);
    }

    bool hasSelection = !selectedId.empty();
    updateButton->setEnabled(hasSelection);
    deleteButton->setEnabled(hasSelection);
}

void PeopleScreen::selectPerson(const std::string& personId)
{
    selectedId = personId;
    for (int i = 0; i < rowsLayout->count(); ++i) {
        RecordRow* row = dynamic_cast<RecordRow*>(rowsLayout->itemAt(i)->widget());
        if (row != nullptr) {
            row->setCurrent(row->property("recordId").toString() == Kit::qs(personId));
        }
    }
    updateButton->setEnabled(!selectedId.empty());
    deleteButton->setEnabled(!selectedId.empty());
    showDetail();
}

void PeopleScreen::showDetail()
{
    detailPages->setCurrentIndex(0);
    Person person;
    if (selectedId.empty() || !manager.people().searchPerson(manager.openCaseId(), selectedId, person)) {
        detailBanner->setText(manager.hasOpenCase() ? "NO PERSON SELECTED" : "NO CASE OPEN");
        photoCaption->setText("FILE PHOTO");
        idValue->setText("-");
        caseValue->setText(manager.hasOpenCase() ? Kit::qs(manager.openCaseId()) : "-");
        nameValue->setText("-");
        roleValue->setText("-");
        typeValue->setText("-");
        interviewedValue->setText("-");
        Kit::setParagraph(descriptionValue, "Add a person or pick one from the list.", Kit::Text::BodyMd);
        return;
    }

    detailBanner->setText(QString("%1 - %2").arg(Kit::qs(person.personId), Kit::qs(person.name).toUpper()));
    photoCaption->setText("FILE PHOTO · " + Kit::qs(person.personId));
    idValue->setText(Kit::qs(person.personId));
    caseValue->setText(Kit::qs(person.caseId));
    nameValue->setText(Kit::qs(person.name));
    roleValue->setText(Kit::qs(person.role));
    typeValue->setText(Kit::qs(person.type));
    interviewedValue->setText(person.interviewed ? "Yes" : "No");
    QString description = person.description.empty() ? QString("No description.") : "\"" + Kit::qs(person.description) + "\"";
    Kit::setParagraph(descriptionValue, description, Kit::Text::BodyMd);
}

void PeopleScreen::searchPerson()
{
    std::string id = Kit::ss(search->text());
    if (id.empty()) {
        listStatus->showError("Please enter a person ID.");
        return;
    }
    std::string caseId = manager.openCaseId();
    Person person;
    if (!manager.people().searchPerson(caseId, id, person)) {
        listStatus->showError("Person not found.");
        return;
    }
    if (detailPages->currentIndex() == 1) {
        closeForm();
    }
    selectPerson(person.personId);
    int position = manager.people().indexOf(caseId, person.personId) + 1;
    listStatus->showDone(QString("Found %1 at node %2.").arg(Kit::qs(person.personId)).arg(position));
}

void PeopleScreen::markFieldError(QLineEdit* field, QLabel* caption, bool error)
{
    field->setProperty("error", error);
    Kit::repolish(field);
    Kit::setTone(caption, error ? "error" : "muted");
}

void PeopleScreen::startForm(bool addMode)
{
    if (!manager.hasOpenCase()) {
        listStatus->showError("Open a case first.");
        return;
    }

    adding = addMode;
    idErrorRow->hide();
    markFieldError(idField, idCaption, false);
    markFieldError(nameField, nameCaption, false);

    if (adding) {
        editingId.clear();
        formBanner->setText("ADD PERSON - NEW RECORD");
        idField->clear();
        idField->setReadOnly(false);
        nameField->clear();
        roleField->clear();
        descriptionField->clear();
        statementField->clear();
        chooseType(true);
        idField->setFocus();
        listStatus->showDone("Fill in the new person's details.");
    } else {
        Person person;
        if (!manager.people().searchPerson(manager.openCaseId(), selectedId, person)) {
            listStatus->showError("Select a person first.");
            return;
        }
        editingId = person.personId;
        formBanner->setText("UPDATE PERSON - " + Kit::qs(person.personId));
        idField->setText(Kit::qs(person.personId));
        idField->setReadOnly(true);
        nameField->setText(Kit::qs(person.name));
        roleField->setText(Kit::qs(person.role));
        descriptionField->setPlainText(Kit::qs(person.description));
        statementField->setPlainText(Kit::qs(person.statement));
        chooseType(person.type == "Suspect");
        nameField->setFocus();
        listStatus->showDone("Editing " + Kit::qs(person.personId) + ".");
    }
    detailStatus->showDone(adding ? "New record ready." : "Change the fields, then save.");
    detailPages->setCurrentIndex(1);
}

void PeopleScreen::chooseType(bool suspect)
{
    suspectChoice->setChecked(suspect);
    witnessChoice->setChecked(!suspect);
    statementField->setEnabled(!suspect);
}

void PeopleScreen::saveForm()
{
    Person person;
    person.personId = adding ? Kit::ss(idField->text()) : editingId;
    person.name = Kit::ss(nameField->text());
    person.role = Kit::ss(roleField->text());
    person.type = suspectChoice->isChecked() ? "Suspect" : "Witness";
    person.description = Kit::ss(descriptionField->toPlainText().simplified());
    person.statement = person.type == "Witness" ? Kit::ss(statementField->toPlainText().simplified()) : std::string();

    Result result = adding ? manager.addPerson(person) : manager.updatePerson(editingId, person);

    markFieldError(idField, idCaption, false);
    markFieldError(nameField, nameCaption, false);
    idErrorRow->hide();

    if (!result.success) {
        QString message = Kit::qs(result.message);
        QString reason = message;
        if (message.contains("ID")) {
            markFieldError(idField, idCaption, true);
            idError->setText(message);
            idErrorRow->show();
            if (Kit::ss(idField->text()).empty()) {
                reason = "Person ID required.";
            }
            idField->setFocus();
        } else if (message.contains("name")) {
            markFieldError(nameField, nameCaption, true);
            reason = "Name required.";
            nameField->setFocus();
        }
        detailStatus->showError("Validation failed: " + reason);
        return;
    }

    std::string savedId = person.personId;
    selectedId = savedId;
    closeForm();
    rebuildRows();
    selectPerson(savedId);
    syncChrome();
    listStatus->showDone(peopleCountText());
    detailStatus->showDone(Kit::qs(result.message));
}

void PeopleScreen::closeForm()
{
    detailPages->setCurrentIndex(0);
    idErrorRow->hide();
}

void PeopleScreen::deleteSelected()
{
    Person person;
    std::string caseId = manager.openCaseId();
    if (!manager.people().searchPerson(caseId, selectedId, person)) {
        listStatus->showError("Select a person first.");
        return;
    }

    QString who = Kit::qs(person.personId) + " " + Kit::qs(person.name);
    bool sure = ConfirmDialog::ask(this, "Confirm deletion",
                                   "Delete " + who + "? You can undo this with Ctrl+Z.", "Delete");
    if (!sure) {
        detailStatus->showDone("Delete cancelled.");
        return;
    }

    int position = manager.people().indexOf(caseId, person.personId);
    Result result = manager.deletePerson(person.personId);
    if (!result.success) {
        detailStatus->showError(Kit::qs(result.message));
        return;
    }

    selectedId.clear();
    Person next;
    int total = manager.people().count(caseId);
    if (total > 0 && manager.people().getAt(caseId, position < total ? position : total - 1, next)) {
        selectedId = next.personId;
    }
    closeForm();
    rebuildRows();
    showDetail();
    syncChrome();
    listStatus->showDone(peopleCountText());
    detailStatus->showDone("Deleted " + who + ".");
}

void PeopleScreen::undoFinished(const QString& label, const Result& result)
{
    syncChrome();
    if (!result.success) {
        detailStatus->showError(Kit::qs(result.message));
        return;
    }

    std::string id = Kit::ss(label.section(' ', 1, 1));
    if (manager.people().exists(manager.openCaseId(), id)) {
        rebuildRows();
        selectPerson(id);
    }

    QString line = "Undone: " + label;
    QString name = recordName(Kit::qs(id));
    if (!name.isEmpty()) {
        line += " " + name;
    }
    listStatus->showDone(Kit::qs(result.message));
    detailStatus->showDone(line + ".");
}
