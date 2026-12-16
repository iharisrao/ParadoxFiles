#pragma once

#include <string>
#include "widgets/BaseScreen.h"

class BottomBar;
class BrushBanner;
class CaseHeader;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class StatusLine;

class EvidenceScreen : public BaseScreen
{
public:
    explicit EvidenceScreen(CaseManager& manager, QWidget* parent = nullptr);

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
    void markRows();
    bool moveCursorTo(const std::string& evidenceId);
    void selectEvidence(const std::string& evidenceId);
    void showDetail();
    void updateNavigation();
    void step(bool forward);
    void setSearchByTitle(bool byTitle);
    void setAlphabetical(bool alphabetical);
    void searchEvidence();
    void startForm(bool addMode);
    void saveForm();
    void closeForm();
    void deleteSelected();
    void markFieldError(QLineEdit* field, QLabel* caption, bool error);
    QString countText() const;

    CaseHeader* header;
    BottomBar* bottom;
    QLabel* subtitle;
    QLineEdit* search;
    QPushButton* byIdButton;
    QPushButton* byTitleButton;
    QPushButton* foundOrderButton;
    QPushButton* alphabetButton;
    QStackedWidget* listPages;
    QVBoxLayout* rowsLayout;
    QPushButton* addButton;
    QPushButton* updateButton;
    QPushButton* deleteButton;
    StatusLine* listStatus;

    QStackedWidget* detailPages;
    BrushBanner* detailBanner;
    QLabel* idValue;
    QLabel* caseValue;
    QLabel* titleValue;
    QLabel* categoryValue;
    QLabel* foundValue;
    QLabel* descriptionValue;
    QPushButton* previousButton;
    QPushButton* nextButton;
    QLabel* counter;
    StatusLine* detailStatus;

    BrushBanner* formBanner;
    QLabel* idCaption;
    QLineEdit* idField;
    QLabel* idError;
    QWidget* idErrorRow;
    QLabel* formCaseValue;
    QLabel* titleCaption;
    QLineEdit* titleField;
    QLineEdit* categoryField;
    QLineEdit* foundField;
    QPlainTextEdit* descriptionField;

    std::string editingId;
    bool adding;
    bool searchByTitle;
    bool alphabetical;
};
