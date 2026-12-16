#pragma once

#include <string>
#include "widgets/BaseScreen.h"

class BottomBar;
class BstDiagram;
class CaseHeader;
class ChipFlow;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class StatusLine;

const int MAX_COLLAPSED = 64;

class CaseFileTreeScreen : public BaseScreen
{
public:
    explicit CaseFileTreeScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    bool showsUndo() const override;

protected:
    void undoFinished(const QString& label, const Result& result) override;

private:
    QWidget* buildTreePage();
    QWidget* buildBstPage();
    void syncChrome();
    void showPage(int index);
    void rebuildTree();
    void selectNode(const std::string& id);
    void toggleNode(const std::string& id);
    bool isCollapsed(const std::string& id) const;
    bool isHidden(const TreeNodeInfo& info) const;
    void showNodeDetails();
    void searchNode();
    void runTreeTraversal(int kind);
    void refreshBst();
    void runBstTraversal(int kind);
    void searchBst();

    CaseHeader* header;
    BottomBar* bottom;
    QLabel* subtitle;
    QPushButton* treeTab;
    QPushButton* bstTab;
    QStackedWidget* pages;

    QVBoxLayout* treeRows;
    StatusLine* treeStatus;
    QLabel* nodeValue;
    QLabel* parentValue;
    QLabel* childrenValue;
    QLabel* levelValue;
    QLabel* pathValue;
    QLabel* treeInfo;
    QLineEdit* nodeSearch;
    QPushButton* treeOrder[3];
    ChipFlow* treeChips;
    StatusLine* traversalStatus;

    BstDiagram* diagram;
    StatusLine* diagramStatus;
    QLineEdit* titleSearch;
    QLabel* bstInfo;
    QPushButton* bstOrder[3];
    ChipFlow* bstChips;
    QLabel* bstNote;
    StatusLine* bstStatus;

    std::string selectedId;
    std::string treeCase;
    std::string collapsed[MAX_COLLAPSED];
    int collapsedCount;
    int treeKind;
    int bstKind;
};
