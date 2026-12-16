#pragma once

#include "widgets/BaseScreen.h"

class BrushBanner;
class QGridLayout;
class QLabel;
class QPushButton;
class StatusLine;

class CaseIntroScreen : public BaseScreen
{
public:
    explicit CaseIntroScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;

private:
    QWidget* buildBriefing();
    QWidget* buildPeople();
    void fillPeople(const std::string& caseId);
    void clearPeople();

    BrushBanner* banner;
    QLabel* summaryValue;
    QLabel* locationValue;
    QLabel* timeValue;
    QLabel* difficultyValue;
    QLabel* statusValue;
    QLabel* profiles;
    QGridLayout* peopleGrid;
    StatusLine* status;
    QPushButton* beginButton;
};
