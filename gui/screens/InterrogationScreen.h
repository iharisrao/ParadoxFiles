#pragma once

#include <string>
#include "models/Person.h"
#include "widgets/BaseScreen.h"

class BottomBar;
class CaseHeader;
class ChipFlow;
class DialogueBox;
class QLabel;
class QPushButton;
class QVBoxLayout;
class SceneStage;
class StatusLine;

class InterrogationScreen : public BaseScreen
{
public:
    explicit InterrogationScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    bool showsUndo() const override;

protected:
    void undoFinished(const QString& label, const Result& result) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QWidget* buildSidePanel();
    void rebuildRoster();
    void rebuildQueue();
    void syncChrome();
    void callIn(const std::string& personId);
    void bringNext();
    void seat(const Person& witness);
    void advanceTalk();

    CaseHeader* header;
    BottomBar* bottom;
    SceneStage* stage;
    DialogueBox* dialogue;
    QVBoxLayout* rosterList;
    ChipFlow* queueChips;
    QLabel* queueCaption;
    QPushButton* nextButton;
    StatusLine* status;
    Person seated;
    std::string seenCase;
    int talkStep;
    int ticket;
};
