#pragma once

#include <string>
#include "widgets/BaseScreen.h"

class BrushBanner;
class CaseCarousel;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class StatusLine;

const int LEVEL_COUNT = 3;

class CaseArchivesScreen : public BaseScreen
{
public:
    explicit CaseArchivesScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    void goBack() override;

private:
    QWidget* buildCarouselPanel();
    QWidget* buildRecordsPanel();
    QWidget* buildFormPage();
    void showCarousel();
    int currentIndex() const;
    bool currentRecord(CaseRecord& record) const;
    bool walkTo(const std::string& caseId);
    void openCurrent();
    void showNext();
    void searchCase();
    void startForm(bool addMode);
    void saveForm();
    void closeForm();
    void deleteCurrent();
    void chooseLevel(int index);
    QString chosenLevel() const;

    CaseCarousel* carousel;
    QLabel* counter;
    QPushButton* openButton;
    QPushButton* nextButton;
    QStackedWidget* sidePages;
    QLineEdit* search;
    QPushButton* updateButton;
    QPushButton* deleteButton;
    BrushBanner* formBanner;
    QLineEdit* idField;
    QLineEdit* titleField;
    QLineEdit* locationField;
    QLineEdit* timeField;
    QPlainTextEdit* summaryField;
    QPushButton* levelButtons[LEVEL_COUNT];
    QLabel* formError;
    StatusLine* status;
    bool adding;
    std::string editingId;
};
