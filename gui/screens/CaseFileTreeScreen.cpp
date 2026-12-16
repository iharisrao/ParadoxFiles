#include "screens/CaseFileTreeScreen.h"

#include <QAbstractButton>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <functional>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/BstDiagram.h"
#include "widgets/CaseHeader.h"
#include "widgets/ChipFlow.h"
#include "widgets/Panel.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

namespace
{
    const char* TREE_ORDER_TEXT[3] = {"PRE-ORDER", "POST-ORDER", "LEVEL-ORDER"};
    const char* BST_ORDER_TEXT[3] = {"IN-ORDER", "PRE-ORDER", "POST-ORDER"};

    QWidget* detailField(const QString& caption, QLabel* value)
    {
        QWidget* block = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(block);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(2);
        layout->addWidget(Kit::label(caption, Kit::Text::LabelSm, "muted"));
        layout->addWidget(value);
        return block;
    }

    QPushButton* orderButton(const QString& text)
    {
        QPushButton* button = Kit::button(text, "choice", Kit::Text::LabelSm);
        button->setCheckable(true);
        button->setMinimumHeight(30);
        return button;
    }
}

class TreeRow : public QAbstractButton
{
public:
    TreeRow(const TreeNodeInfo& node, bool collapsedNode, QWidget* parent = nullptr)
        : QAbstractButton(parent),
          text(Kit::qs(node.label)),
          level(node.level),
          hasChildren(node.childCount > 0),
          collapsed(collapsedNode),
          current(false)
    {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::NoFocus);
        setFixedHeight(28);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setCurrent(bool value)
    {
        current = value;
        update();
    }

    std::function<void()> onToggle;

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        int arrowLeft = 8 + level * 20;
        if (hasChildren && event->position().x() >= arrowLeft && event->position().x() <= arrowLeft + 20 && onToggle) {
            onToggle();
            event->accept();
            return;
        }
        QAbstractButton::mousePressEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        if (hasChildren && onToggle) {
            onToggle();
            event->accept();
            return;
        }
        QAbstractButton::mouseDoubleClickEvent(event);
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        int left = 8 + level * 20;
        QColor teal = Kit::Color::Primary;
        if (current) {
            QRect box(left + 20, 0, width() - left - 24, height());
            QColor fill = Kit::Color::PrimaryContainer;
            fill.setAlpha(102);
            painter.fillRect(box, fill);
            QColor edge = teal;
            edge.setAlpha(166);
            painter.setPen(edge);
            painter.drawRect(box.adjusted(0, 0, -1, -1));
            painter.fillRect(box.left(), 0, 3, height(), teal);
            painter.fillRect(box.left(), 0, 8, 2, teal);
            painter.fillRect(box.left(), height() - 2, 8, 2, teal);
            painter.fillRect(box.right() - 2, 0, 3, height(), teal);
            painter.fillRect(box.right() - 7, 0, 8, 2, teal);
            painter.fillRect(box.right() - 7, height() - 2, 8, 2, teal);
        } else if (underMouse()) {
            painter.fillRect(QRect(left + 20, 0, width() - left - 24, height()), Kit::Color::SurfaceElevated);
        }

        if (hasChildren) {
            painter.setFont(Kit::iconFont(16));
            painter.setPen(Kit::Color::OnSurfaceVariant);
            char16_t arrow = collapsed ? Kit::Icon::ChevronRight : Kit::Icon::ExpandMore;
            painter.drawText(QRect(left, 0, 20, height()), Qt::AlignCenter, QString(QChar(arrow)));
        }

        QFont font = Kit::font(level == 0 ? Kit::Text::LabelLg : Kit::Text::LabelMd);
        painter.setFont(font);
        painter.setPen(current ? teal : (hasChildren ? Kit::Color::OnSurface : QColor(0xC8, 0xC3, 0xB6)));
        int textLeft = left + 28;
        QString shown = QFontMetrics(font).elidedText(text, Qt::ElideRight, width() - textLeft - 10);
        painter.drawText(QRect(textLeft, 0, width() - textLeft - 10, height()), Qt::AlignLeft | Qt::AlignVCenter, shown);
    }

private:
    QString text;
    int level;
    bool hasChildren;
    bool collapsed;
    bool current;
};

CaseFileTreeScreen::CaseFileTreeScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      collapsedCount(0),
      treeKind(0),
      bstKind(0)
{
    setBackTarget(ScreenId::InvestigationRoom);

    header = new CaseHeader(manager, ScreenId::CaseFileTree);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("CASE FILE", Kit::Text::Display);
    subtitle = Kit::label(QString(), Kit::Text::Title, "muted");
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    treeTab = Kit::button("CASE FILE (GENERAL TREE)", "tab", Kit::Text::LabelMd);
    bstTab = Kit::button("EVIDENCE INDEX (BST)", "tab", Kit::Text::LabelMd);
    treeTab->setCheckable(true);
    bstTab->setCheckable(true);
    connect(treeTab, &QPushButton::clicked, this, [this]() { showPage(0); });
    connect(bstTab, &QPushButton::clicked, this, [this]() { showPage(1); });

    QHBoxLayout* top = new QHBoxLayout;
    top->setSpacing(8);
    top->addLayout(titleBlock, 1);
    top->addWidget(treeTab, 0, Qt::AlignBottom);
    top->addWidget(bstTab, 0, Qt::AlignBottom);

    pages = new QStackedWidget;
    pages->addWidget(buildTreePage());
    pages->addWidget(buildBstPage());

    bottom = new BottomBar(true);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });
    connect(bottom, &BottomBar::undoClicked, this, [this]() { performUndo(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 22, 32, 14);
    page->setSpacing(18);
    page->addWidget(header);
    page->addLayout(top);
    page->addWidget(pages, 1);
    page->addWidget(bottom);
    showPage(0);
}

QWidget* CaseFileTreeScreen::buildTreePage()
{
    Panel* index = new Panel;
    QHBoxLayout* indexTop = new QHBoxLayout;
    indexTop->addWidget(Kit::label("FILING INDEX", Kit::Text::Heading));
    indexTop->addStretch();
    indexTop->addWidget(Kit::label("CLICK NODE TO INSPECT", Kit::Text::LabelSm, "muted"));

    QWidget* rowsHolder = new QWidget;
    treeRows = new QVBoxLayout(rowsHolder);
    treeRows->setContentsMargins(0, 0, 0, 0);
    treeRows->setSpacing(2);
    treeRows->addStretch();
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(rowsHolder);
    treeStatus = new StatusLine;

    QVBoxLayout* indexLayout = new QVBoxLayout(index);
    indexLayout->setContentsMargins(20, 20, 20, 16);
    indexLayout->setSpacing(12);
    indexLayout->addLayout(indexTop);
    indexLayout->addWidget(scroll, 1);
    indexLayout->addWidget(treeStatus);

    Panel* details = new Panel;
    nodeValue = Kit::label(QString(), Kit::Text::BodyMd);
    parentValue = Kit::label(QString(), Kit::Text::BodyMd);
    childrenValue = Kit::label(QString(), Kit::Text::BodyMd);
    levelValue = Kit::label(QString(), Kit::Text::BodyMd);
    pathValue = Kit::paragraph(QString(), Kit::Text::BodySm, "teal");
    QGridLayout* grid = new QGridLayout;
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(10);
    grid->addWidget(detailField("NODE", nodeValue), 0, 0);
    grid->addWidget(detailField("PARENT", parentValue), 0, 1);
    grid->addWidget(detailField("CHILDREN", childrenValue), 1, 0);
    grid->addWidget(detailField("LEVEL", levelValue), 1, 1);
    grid->addWidget(detailField("PATH", pathValue), 2, 0, 1, 2);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    QVBoxLayout* detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(20, 18, 20, 16);
    detailsLayout->setSpacing(12);
    detailsLayout->addWidget(new BrushBanner("NODE DETAILS"));
    detailsLayout->addLayout(grid);

    Panel* info = new Panel;
    treeInfo = Kit::label(QString(), Kit::Text::LabelLg);
    nodeSearch = Kit::searchField("Search node");
    nodeSearch->setMaximumWidth(220);
    connect(nodeSearch, &QLineEdit::returnPressed, this, [this]() { searchNode(); });
    QVBoxLayout* infoText = new QVBoxLayout;
    infoText->setSpacing(0);
    infoText->addWidget(Kit::label("TREE INFO", Kit::Text::LabelSm, "muted"));
    infoText->addWidget(treeInfo);
    QHBoxLayout* infoLayout = new QHBoxLayout(info);
    infoLayout->setContentsMargins(20, 12, 20, 12);
    infoLayout->addLayout(infoText, 1);
    infoLayout->addWidget(nodeSearch);

    Panel* traversal = new Panel;
    QHBoxLayout* traversalTop = new QHBoxLayout;
    traversalTop->setSpacing(4);
    traversalTop->addWidget(Kit::label("TRAVERSAL", Kit::Text::Heading));
    traversalTop->addStretch();
    for (int i = 0; i < 3; ++i) {
        treeOrder[i] = orderButton(TREE_ORDER_TEXT[i]);
        connect(treeOrder[i], &QPushButton::clicked, this, [this, i]() { runTreeTraversal(i); });
        traversalTop->addWidget(treeOrder[i]);
    }
    treeChips = new ChipFlow;
    traversalStatus = new StatusLine;
    QVBoxLayout* traversalLayout = new QVBoxLayout(traversal);
    traversalLayout->setContentsMargins(20, 16, 20, 16);
    traversalLayout->setSpacing(12);
    traversalLayout->addLayout(traversalTop);
    traversalLayout->addWidget(treeChips);
    traversalLayout->addStretch();
    traversalLayout->addWidget(traversalStatus);

    QVBoxLayout* right = new QVBoxLayout;
    right->setSpacing(16);
    right->addWidget(details);
    right->addWidget(info);
    right->addWidget(traversal, 1);

    QWidget* page = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);
    layout->addWidget(index, 5);
    layout->addLayout(right, 7);
    return page;
}

QWidget* CaseFileTreeScreen::buildBstPage()
{
    Panel* left = new Panel;
    diagram = new BstDiagram(manager);
    diagramStatus = new StatusLine;
    QVBoxLayout* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(20, 20, 20, 16);
    leftLayout->setSpacing(12);
    leftLayout->addWidget(new BrushBanner("EVIDENCE INDEX (BST)"));
    leftLayout->addWidget(diagram, 1);
    leftLayout->addWidget(diagramStatus);

    Panel* right = new Panel;
    titleSearch = Kit::searchField("Search by title");
    connect(titleSearch, &QLineEdit::returnPressed, this, [this]() { searchBst(); });
    bstInfo = Kit::label(QString(), Kit::Text::LabelMd);
    QHBoxLayout* metrics = new QHBoxLayout;
    metrics->addWidget(Kit::label("BST METRICS", Kit::Text::LabelSm, "muted"));
    metrics->addStretch();
    metrics->addWidget(bstInfo);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->setSpacing(4);
    for (int i = 0; i < 3; ++i) {
        bstOrder[i] = orderButton(BST_ORDER_TEXT[i]);
        connect(bstOrder[i], &QPushButton::clicked, this, [this, i]() { runBstTraversal(i); });
        buttons->addWidget(bstOrder[i]);
    }
    bstChips = new ChipFlow;
    bstNote = Kit::paragraph(QString(), Kit::Text::BodySm, "teal");
    bstStatus = new StatusLine;

    QVBoxLayout* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(20, 20, 20, 16);
    rightLayout->setSpacing(12);
    rightLayout->addWidget(titleSearch);
    rightLayout->addLayout(metrics);
    rightLayout->addWidget(Kit::divider());
    rightLayout->addWidget(Kit::label("TRAVERSAL", Kit::Text::Heading));
    rightLayout->addLayout(buttons);
    rightLayout->addWidget(bstChips);
    rightLayout->addWidget(bstNote);
    rightLayout->addStretch();
    rightLayout->addWidget(bstStatus);

    QWidget* page = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);
    layout->addWidget(left, 8);
    layout->addWidget(right, 4);
    return page;
}

bool CaseFileTreeScreen::showsUndo() const
{
    return true;
}

void CaseFileTreeScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());
}

void CaseFileTreeScreen::showPage(int index)
{
    pages->setCurrentIndex(index);
    treeTab->setChecked(index == 0);
    bstTab->setChecked(index == 1);
}

void CaseFileTreeScreen::refresh()
{
    bool open = manager.hasOpenCase();
    subtitle->setText(open ? QString("CASE FILE %1 · GENERAL TREE + BINARY SEARCH TREE").arg(Kit::digitsOf(manager.openCaseId()))
                           : QString("NO CASE OPEN · GENERAL TREE + BINARY SEARCH TREE"));
    if (treeCase != manager.openCaseId()) {
        treeCase = manager.openCaseId();
        collapsedCount = 0;
        selectedId.clear();
    }
    nodeSearch->clear();
    titleSearch->clear();
    nodeSearch->setEnabled(open);
    titleSearch->setEnabled(open);

    rebuildTree();
    runTreeTraversal(treeKind);
    refreshBst();
    syncChrome();
    if (open) {
        treeStatus->showDone("Hierarchy indexed.");
    } else {
        treeStatus->showError("Open a case first.");
    }
    BaseScreen::refresh();
}

bool CaseFileTreeScreen::isCollapsed(const std::string& id) const
{
    for (int i = 0; i < collapsedCount; ++i) {
        if (collapsed[i] == id) {
            return true;
        }
    }
    return false;
}

bool CaseFileTreeScreen::isHidden(const TreeNodeInfo& info) const
{
    std::string parentId = info.parentId;
    while (!parentId.empty()) {
        if (isCollapsed(parentId)) {
            return true;
        }
        TreeNodeInfo parent;
        if (!manager.caseFileTree().getInfo(parentId, parent)) {
            return false;
        }
        parentId = parent.parentId;
    }
    return false;
}

void CaseFileTreeScreen::toggleNode(const std::string& id)
{
    for (int i = 0; i < collapsedCount; ++i) {
        if (collapsed[i] == id) {
            collapsed[i] = collapsed[collapsedCount - 1];
            --collapsedCount;
            rebuildTree();
            treeStatus->showDone("Branch expanded.");
            return;
        }
    }
    if (collapsedCount < MAX_COLLAPSED) {
        collapsed[collapsedCount] = id;
        ++collapsedCount;
    }
    rebuildTree();
    treeStatus->showDone("Branch collapsed.");
}

void CaseFileTreeScreen::rebuildTree()
{
    while (treeRows->count() > 1) {
        QLayoutItem* item = treeRows->takeAt(0);
        delete item->widget();
        delete item;
    }

    const CaseTree& tree = manager.caseFileTree();
    if (!manager.caseFileTree().contains(selectedId)) {
        selectedId.clear();
    }
    TreeNodeInfo node;
    for (int i = 0; tree.preorderAt(i, node); ++i) {
        if (selectedId.empty()) {
            selectedId = node.id;
        }
        if (isHidden(node)) {
            continue;
        }
        TreeRow* row = new TreeRow(node, isCollapsed(node.id));
        row->setProperty("nodeId", Kit::qs(node.id));
        row->setCurrent(node.id == selectedId);
        std::string id = node.id;
        row->onToggle = [this, id]() { toggleNode(id); };
        connect(row, &QAbstractButton::clicked, this, [this, id]() { selectNode(id); });
        treeRows->insertWidget(treeRows->count() - 1, row);
    }

    treeInfo->setText(QString("TOTAL NODES %1 · HEIGHT %2").arg(tree.count()).arg(qMax(0, tree.height())));
    showNodeDetails();
}

void CaseFileTreeScreen::selectNode(const std::string& id)
{
    selectedId = id;
    for (int i = 0; i < treeRows->count(); ++i) {
        TreeRow* row = dynamic_cast<TreeRow*>(treeRows->itemAt(i)->widget());
        if (row != nullptr) {
            row->setCurrent(row->property("nodeId").toString() == Kit::qs(id));
        }
    }
    showNodeDetails();
}

void CaseFileTreeScreen::showNodeDetails()
{
    TreeNodeInfo info;
    if (selectedId.empty() || !manager.caseFileTree().getInfo(selectedId, info)) {
        nodeValue->setText("-");
        parentValue->setText("-");
        childrenValue->setText("-");
        levelValue->setText("-");
        Kit::setParagraph(pathValue, manager.hasOpenCase() ? "Select a node." : "No case is open.", Kit::Text::BodySm);
        return;
    }
    nodeValue->setText(Kit::qs(info.label));
    parentValue->setText(info.parentLabel.empty() ? QString("none (root)") : Kit::qs(info.parentLabel));
    childrenValue->setText(info.childCount == 0 ? QString("none (leaf)") : QString::number(info.childCount));
    levelValue->setText(QString::number(info.level));
    QString path = Kit::qs(info.path).replace(" > ", QString(" ") + QChar(0x203A) + " ");
    Kit::setParagraph(pathValue, path, Kit::Text::BodySm);
}

void CaseFileTreeScreen::searchNode()
{
    QString text = nodeSearch->text().trimmed();
    if (text.isEmpty()) {
        treeStatus->showError("Please enter a node name.");
        return;
    }
    const CaseTree& tree = manager.caseFileTree();
    TreeNodeInfo node;
    for (int i = 0; tree.preorderAt(i, node); ++i) {
        QString label = Kit::qs(node.label);
        if (label.compare(text, Qt::CaseInsensitive) == 0 || Kit::qs(node.id).compare(text, Qt::CaseInsensitive) == 0
            || label.contains(text, Qt::CaseInsensitive)) {
            collapsedCount = 0;
            selectedId = node.id;
            rebuildTree();
            treeStatus->showDone(QString("Found %1 at level %2.").arg(label).arg(node.level));
            return;
        }
    }
    treeStatus->showError("Node not found.");
}

void CaseFileTreeScreen::runTreeTraversal(int kind)
{
    treeKind = kind;
    for (int i = 0; i < 3; ++i) {
        treeOrder[i]->setChecked(i == kind);
    }
    const CaseTree& tree = manager.caseFileTree();
    std::string order;
    if (kind == 0) {
        order = tree.preorder();
    } else if (kind == 1) {
        order = tree.postorder();
    } else {
        order = tree.levelOrder();
    }
    treeChips->setFromList(Kit::qs(order), ", ");
    if (!manager.hasOpenCase() || tree.isEmpty()) {
        traversalStatus->showError("The tree is empty.");
        return;
    }
    QString name = kind == 0 ? "Pre-order" : (kind == 1 ? "Post-order" : "Level-order (uses the queue)");
    traversalStatus->showDone(QString("%1 traversal complete (%2 nodes).").arg(name).arg(tree.count()));
}

void CaseFileTreeScreen::refreshBst()
{
    diagram->rebuild();
    diagram->setHighlight(QString());
    int nodes = diagram->nodeCount();
    int treeHeight = qMax(0, diagram->treeHeight());
    bstInfo->setText(QString("NODES %1 · HEIGHT %2").arg(nodes).arg(treeHeight));
    if (nodes == 0) {
        diagramStatus->showError("The BST is empty.");
    } else {
        diagramStatus->showDone(QString("BST built from %1 titles · height %2 · %3")
                                    .arg(nodes)
                                    .arg(treeHeight)
                                    .arg(diagram->isBalanced() ? "balanced" : "not balanced"));
    }
    runBstTraversal(bstKind);
}

void CaseFileTreeScreen::runBstTraversal(int kind)
{
    bstKind = kind;
    for (int i = 0; i < 3; ++i) {
        bstOrder[i]->setChecked(i == kind);
    }
    const EvidenceBST& tree = manager.evidenceIndex();
    std::string order;
    if (kind == 0) {
        order = tree.inorder();
    } else if (kind == 1) {
        order = tree.preorder();
    } else {
        order = tree.postorder();
    }
    bstChips->setFromList(Kit::qs(order), ", ");
    const char* notes[3] = {
        "In-order of a BST = alphabetical order.",
        "Pre-order visits the root first, then left, then right.",
        "Post-order visits left, right, then the root last."
    };
    Kit::setParagraph(bstNote, notes[kind], Kit::Text::BodySm);
    if (tree.isEmpty()) {
        bstStatus->showError("The BST is empty.");
        return;
    }
    const char* names[3] = {"In-order", "Pre-order", "Post-order"};
    bstStatus->showDone(QString("%1 traversal complete.").arg(names[kind]));
}

void CaseFileTreeScreen::searchBst()
{
    QString text = titleSearch->text().trimmed();
    if (text.isEmpty()) {
        bstStatus->showError("Please enter a title.");
        return;
    }
    Evidence item;
    if (!manager.findEvidenceByTitle(Kit::ss(text), item)) {
        diagram->setHighlight(QString());
        bstStatus->showError("Title not found in the BST.");
        return;
    }
    diagram->setHighlight(Kit::qs(item.evidenceId));
    bstStatus->showDone(QString("Found %1 · %2.").arg(Kit::qs(item.evidenceId), Kit::qs(item.title)));
}

void CaseFileTreeScreen::undoFinished(const QString&, const Result& result)
{
    syncChrome();
    if (result.success) {
        treeStatus->showDone(Kit::qs(result.message));
    } else {
        treeStatus->showError(Kit::qs(result.message));
    }
}
