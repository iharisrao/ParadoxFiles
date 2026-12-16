#pragma once

#include "widgets/BaseScreen.h"

class BottomBar;
class CaseHeader;
class DeskView;
class QLabel;
class QPushButton;
class StatusLine;

class InvestigationRoomScreen : public BaseScreen
{
public:
    explicit InvestigationRoomScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    bool showsUndo() const override;

protected:
    void undoFinished(const QString& label, const Result& result) override;

private:
    QWidget* buildDesk();
    QWidget* buildStatusPanel();
    QWidget* statusRow(const QString& caption, QLabel* value, bool underline);
    void syncChrome();

    CaseHeader* header;
    BottomBar* bottom;
    QLabel* subtitle;
    DeskView* desk;
    StatusLine* deskStatus;
    QLabel* peopleValue;
    QLabel* evidenceValue;
    QLabel* waitingValue;
    QLabel* linksValue;
    QLabel* lastValue;
    QPushButton* conclusionButton;
    StatusLine* caseStatus;
};
