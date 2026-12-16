#pragma once

#include "widgets/BaseScreen.h"

class BoardCanvas;
class BottomBar;
class BrushBanner;
class CaseHeader;
class ChipFlow;
class PickBox;
class QLabel;
class QPushButton;
class StatusLine;

class BoardScreen : public BaseScreen
{
public:
    explicit BoardScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    bool showsUndo() const override;

protected:
    void undoFinished(const QString& label, const Result& result) override;

private:
    QWidget* buildBoardPanel();
    QWidget* buildControlPanel();
    void syncChrome();
    void fillPickers();
    void rebuildBoard();
    void selectPin(const QString& id);
    void showSelected();
    void connectItems(bool add);
    void explore(bool depthFirst);
    void showChain();
    void showMostConnected();
    void setConnectResult(bool success, const QString& text);
    QString metricsText() const;

    CaseHeader* header;
    BottomBar* bottom;
    QLabel* subtitle;
    BoardCanvas* canvas;
    StatusLine* boardStatus;
    QLabel* boardMetrics;
    BrushBanner* selectedBanner;
    QLabel* selectedMeta;
    PickBox* itemA;
    PickBox* itemB;
    QPushButton* connectButton;
    QPushButton* disconnectButton;
    QLabel* connectResult;
    QPushButton* bfsButton;
    QPushButton* dfsButton;
    ChipFlow* exploreChips;
    PickBox* chainFrom;
    PickBox* chainTo;
    QPushButton* chainButton;
    QLabel* chainResult;
    QPushButton* mostButton;
    QLabel* infoLine;
};
