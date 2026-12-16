#pragma once

#include <string>
#include "models/Person.h"
#include "widgets/BaseScreen.h"

class BottomBar;
class BrushBanner;
class CaseHeader;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class StatusLine;

class InterviewsScreen : public BaseScreen
{
public:
    explicit InterviewsScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    bool showsUndo() const override;

protected:
    void undoFinished(const QString& label, const Result& result) override;

private:
    QWidget* buildQueueStrip();
    QWidget* buildRosterPanel();
    QWidget* buildTranscriptPanel();
    void syncChrome();
    void rebuildQueue();
    void rebuildRoster();
    void selectWitness(const std::string& personId);
    void updateButtons();
    void showTranscript();
    void addToQueue();
    void interviewNext();
    int witnessCount(int& interviewed) const;

    CaseHeader* header;
    BottomBar* bottom;
    QLabel* subtitle;
    QHBoxLayout* queueChips;
    QLabel* queueSize;
    QVBoxLayout* rowsLayout;
    QPushButton* queueButton;
    StatusLine* rosterStatus;
    BrushBanner* transcriptBanner;
    QStackedWidget* transcriptPages;
    QLabel* questionLabel;
    QLabel* questionText;
    QLabel* answerLabel;
    QLabel* answerText;
    QPushButton* interviewButton;
    StatusLine* transcriptStatus;

    std::string selectedId;
    std::string transcriptCase;
    Person lastWitness;
    bool hasTranscript;
};
