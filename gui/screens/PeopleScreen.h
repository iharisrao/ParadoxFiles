#pragma once

#include <string>
#include "widgets/BaseScreen.h"

class BottomBar;
class BrushBanner;
class CaseHeader;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class StatusLine;

class PeopleScreen : public BaseScreen
{
public:
    explicit PeopleScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    void goBack() override;
    bool showsUndo() const override;

protected:
    void undoFinished(const QString& label, const Result& result) override;

private:
    QWidget* buildListPanel();
    QWidget* buildDetailPanel();
    QWidget* buildDetailPage();
    QWidget* buildFormPage();
    void syncChrome();
    void rebuildRows();
    void selectPerson(const std::string& personId);
    void showDetail();
    void searchPerson();
    void startForm(bool addMode);
    void saveForm();
    void closeForm();
    void deleteSelected();
    void chooseType(bool suspect);
    void markFieldError(QLineEdit* field, QLabel* caption, bool error);
    QString peopleCountText() const;

    CaseHeader* header;
    BottomBar* bottom;
    QLabel* subtitle;
    QLineEdit* search;
    QVBoxLayout* rowsLayout;
    QPushButton* addButton;
    QPushButton* updateButton;
    QPushButton* deleteButton;
    QPushButton* refreshButton;
    StatusLine* listStatus;

    QStackedWidget* detailPages;
    BrushBanner* detailBanner;
    QLabel* photoCaption;
    QLabel* idValue;
    QLabel* caseValue;
    QLabel* nameValue;
    QLabel* roleValue;
    QLabel* typeValue;
    QLabel* interviewedValue;
    QLabel* descriptionValue;
    StatusLine* detailStatus;

    BrushBanner* formBanner;
    QLabel* idCaption;
    QLineEdit* idField;
    QLabel* idError;
    QWidget* idErrorRow;
    QLabel* nameCaption;
    QLineEdit* nameField;
    QLineEdit* roleField;
    QPlainTextEdit* descriptionField;
    QPlainTextEdit* statementField;
    QPushButton* suspectChoice;
    QPushButton* witnessChoice;

    std::string selectedId;
    std::string editingId;
    bool adding;
};
