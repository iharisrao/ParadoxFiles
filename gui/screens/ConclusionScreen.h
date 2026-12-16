#pragma once

#include <QString>
#include <string>
#include "widgets/BaseScreen.h"

class BrushBanner;
class PersonCard;
class QGridLayout;
class QLabel;
class QPushButton;

class ConclusionScreen : public BaseScreen
{
    Q_OBJECT

public:
    explicit ConclusionScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;

signals:
    void concluded(bool correct, const QString& caseLine, const QString& explanation);

private:
    void fillSuspects(const std::string& caseId);
    void pick(PersonCard* chosen);
    void submit();
    void showNote(bool problem, const QString& text);

    BrushBanner* banner;
    QGridLayout* cardsGrid;
    QLabel* noteIcon;
    QLabel* noteText;
    QPushButton* submitButton;
    std::string chosenId;
};
