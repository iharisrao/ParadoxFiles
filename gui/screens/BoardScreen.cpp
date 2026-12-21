#include "screens/BoardScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <string>
#include "widgets/BoardCanvas.h"
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/CaseHeader.h"
#include "widgets/ChipFlow.h"
#include "widgets/Panel.h"
#include "widgets/PickBox.h"
#include "widgets/StatusLine.h"
#include "widgets/Sound.h"
#include "widgets/UiKit.h"

namespace
{
    QPushButton* compactButton(const QString& text, const char* kind)
    {
        QPushButton* button = Kit::button(text, kind, Kit::Text::LabelSm);
        button->setMinimumHeight(32);
        return button;
    }

    QWidget* section(QLayout* content, bool underline)
    {
        QWidget* block = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(block);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        layout->addLayout(content);
        if (underline) {
            layout->addSpacing(2);
            layout->addWidget(Kit::divider());
        }
        return block;
    }

    QLabel* sectionTitle(const QString& text)
    {
        QLabel* title = Kit::label(text, Kit::Text::LabelSm, "muted");
        QFont font = title->font();
        font.setLetterSpacing(QFont::AbsoluteSpacing, 1.6);
        title->setFont(font);
        return title;
    }
}

BoardScreen::BoardScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent)
{
    setBackTarget(ScreenId::InvestigationRoom);

    header = new CaseHeader(manager, ScreenId::Board);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("BOARD", Kit::Text::Display);
    subtitle = Kit::label(QString(), Kit::Text::Title, "muted");
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    QHBoxLayout* panels = new QHBoxLayout;
    panels->setSpacing(24);
    panels->addWidget(buildBoardPanel(), 8);
    panels->addWidget(buildControlPanel(), 4);

    bottom = new BottomBar(true);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });
    connect(bottom, &BottomBar::undoClicked, this, [this]() { performUndo(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 22, 32, 14);
    page->setSpacing(16);
    page->addWidget(header);
    page->addLayout(titleBlock);
    page->addLayout(panels, 1);
    page->addWidget(bottom);
}

QWidget* BoardScreen::buildBoardPanel()
{
    QFrame* panel = new QFrame;
    panel->setProperty("look", "inset");
    panel->setAttribute(Qt::WA_StyledBackground);

    canvas = new BoardCanvas(manager);
    canvas->onPinClicked = [this](const QString& id) { selectPin(id); };

    boardStatus = new StatusLine;
    boardMetrics = Kit::label(QString(), Kit::Text::LabelSm, "muted");
    QHBoxLayout* footer = new QHBoxLayout;
    footer->setSpacing(12);
    footer->addWidget(boardStatus, 1);
    footer->addWidget(boardMetrics, 0, Qt::AlignBottom);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 16, 16, 12);
    layout->setSpacing(8);
    layout->addWidget(canvas, 1);
    layout->addLayout(footer);
    return panel;
}

QWidget* BoardScreen::buildControlPanel()
{
    Panel* panel = new Panel;

    selectedBanner = new BrushBanner;
    selectedBanner->setCompact(true);
    selectedMeta = Kit::paragraph(QString(), Kit::Text::BodySm);
    QVBoxLayout* selectedBox = new QVBoxLayout;
    selectedBox->setSpacing(6);
    selectedBox->addWidget(selectedBanner);
    selectedBox->addWidget(selectedMeta);

    itemA = new PickBox;
    itemB = new PickBox;
    connectButton = compactButton("CONNECT", "primary");
    disconnectButton = compactButton("DISCONNECT", "danger");
    connect(connectButton, &QPushButton::clicked, this, [this]() { connectItems(true); });
    connect(disconnectButton, &QPushButton::clicked, this, [this]() { connectItems(false); });
    connectResult = Kit::paragraph(QString(), Kit::Text::BodySm, "error");
    connectResult->hide();
    QHBoxLayout* pickRow = new QHBoxLayout;
    pickRow->setSpacing(4);
    pickRow->addWidget(itemA);
    pickRow->addWidget(itemB);
    QHBoxLayout* connectRow = new QHBoxLayout;
    connectRow->setSpacing(4);
    connectRow->addWidget(connectButton);
    connectRow->addWidget(disconnectButton);
    QVBoxLayout* connectBox = new QVBoxLayout;
    connectBox->setSpacing(6);
    connectBox->addWidget(sectionTitle("CONNECT"));
    connectBox->addLayout(pickRow);
    connectBox->addLayout(connectRow);
    connectBox->addWidget(connectResult);

    bfsButton = Kit::button("BFS", "choice", Kit::Text::LabelSm);
    dfsButton = Kit::button("DFS", "choice", Kit::Text::LabelSm);
    bfsButton->setCheckable(true);
    dfsButton->setCheckable(true);
    bfsButton->setMinimumHeight(26);
    dfsButton->setMinimumHeight(26);
    connect(bfsButton, &QPushButton::clicked, this, [this]() { explore(false); });
    connect(dfsButton, &QPushButton::clicked, this, [this]() { explore(true); });
    QHBoxLayout* exploreTop = new QHBoxLayout;
    exploreTop->setSpacing(4);
    exploreTop->addWidget(sectionTitle("EXPLORE FROM HERE"));
    exploreTop->addStretch();
    exploreTop->addWidget(bfsButton);
    exploreTop->addWidget(dfsButton);
    exploreChips = new ChipFlow;
    QVBoxLayout* exploreBox = new QVBoxLayout;
    exploreBox->setSpacing(8);
    exploreBox->addLayout(exploreTop);
    exploreBox->addWidget(exploreChips);

    chainFrom = new PickBox;
    chainTo = new PickBox;
    chainButton = compactButton("SHOW CHAIN", "secondary");
    connect(chainButton, &QPushButton::clicked, this, [this]() { showChain(); });
    chainResult = Kit::paragraph(QString(), Kit::Text::BodySm, "teal");
    QHBoxLayout* chainRow = new QHBoxLayout;
    chainRow->setSpacing(4);
    chainRow->addWidget(chainFrom);
    chainRow->addWidget(chainTo);
    QVBoxLayout* chainBox = new QVBoxLayout;
    chainBox->setSpacing(6);
    chainBox->addWidget(sectionTitle("CONNECTION CHAIN"));
    chainBox->addLayout(chainRow);
    chainBox->addWidget(chainButton);
    chainBox->addWidget(chainResult);

    mostButton = Kit::button("MOST CONNECTED", "secondary", Kit::Text::LabelMd);
    mostButton->setMinimumHeight(36);
    connect(mostButton, &QPushButton::clicked, this, [this]() { showMostConnected(); });
    infoLine = Kit::label(QString(), Kit::Text::LabelSm, "muted");
    infoLine->setAlignment(Qt::AlignCenter);
    QVBoxLayout* mostBox = new QVBoxLayout;
    mostBox->setSpacing(6);
    mostBox->addWidget(mostButton);
    mostBox->addWidget(infoLine);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 16, 16, 14);
    layout->setSpacing(10);
    layout->addWidget(section(selectedBox, true));
    layout->addWidget(section(connectBox, true));
    layout->addWidget(section(exploreBox, true));
    layout->addWidget(section(chainBox, true));
    layout->addStretch();
    layout->addWidget(section(mostBox, false));
    return panel;
}

bool BoardScreen::showsUndo() const
{
    return true;
}

void BoardScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());
}

QString BoardScreen::metricsText() const
{
    std::string caseId = manager.openCaseId();
    return QString("VERTICES %1 · EDGES %2 · %3")
        .arg(manager.board().vertexCount(caseId))
        .arg(manager.board().edgeCount(caseId))
        .arg(manager.board().isDirected() ? "DIRECTED" : "UNDIRECTED");
}

void BoardScreen::fillPickers()
{
    PickBox* boxes[4] = {itemA, itemB, chainFrom, chainTo};
    QString keep[4];
    for (int b = 0; b < 4; ++b) {
        keep[b] = boxes[b]->currentId();
        boxes[b]->clear();
    }
    std::string caseId = manager.openCaseId();
    int total = manager.board().vertexCount(caseId);
    for (int i = 0; i < total; ++i) {
        VertexInfo info;
        if (!manager.board().vertexAt(caseId, i, info)) {
            continue;
        }
        for (int b = 0; b < 4; ++b) {
            boxes[b]->addRecord(Kit::qs(info.id), Kit::qs(info.label));
        }
    }
    for (int b = 0; b < 4; ++b) {
        if (!boxes[b]->selectId(keep[b]) && boxes[b]->count() > 0) {
            boxes[b]->setCurrentIndex(qMin(b % 2, boxes[b]->count() - 1));
        }
        boxes[b]->setEnabled(total > 0);
    }
}

void BoardScreen::rebuildBoard()
{
    canvas->rebuild();
    fillPickers();
    QString metrics = metricsText();
    boardMetrics->setText(metrics);
    infoLine->setText(metrics);
    exploreChips->clear();
    bfsButton->setChecked(false);
    dfsButton->setChecked(false);
    chainResult->clear();
    showSelected();
}

void BoardScreen::refresh()
{
    bool open = manager.hasOpenCase();
    subtitle->setText(QString("%1 · GRAPH (%2)")
                          .arg(open ? "CASE FILE " + Kit::digitsOf(manager.openCaseId()) : QString("NO CASE OPEN"))
                          .arg(manager.board().isDirected() ? "DIRECTED" : "UNDIRECTED"));
    canvas->setMostConnected(QString());
    setConnectResult(true, QString());
    rebuildBoard();
    syncChrome();
    bool any = canvas->pinCount() > 0;
    connectButton->setEnabled(any);
    disconnectButton->setEnabled(any);
    bfsButton->setEnabled(any);
    dfsButton->setEnabled(any);
    chainButton->setEnabled(any);
    mostButton->setEnabled(any);
    if (!open) {
        boardStatus->showError("Open a case first.");
    } else if (!any) {
        boardStatus->showError("The board is empty.");
    } else {
        boardStatus->showDone("Board graph synced. Click any pin to inspect connections.");
    }
    BaseScreen::refresh();
}

void BoardScreen::selectPin(const QString& id)
{
    canvas->setSelected(id);
    itemA->selectId(id);
    chainFrom->selectId(id);
    showSelected();
    VertexInfo info;
    std::string caseId = manager.openCaseId();
    int total = manager.board().vertexCount(caseId);
    for (int i = 0; i < total; ++i) {
        if (manager.board().vertexAt(caseId, i, info) && Kit::qs(info.id) == id) {
            boardStatus->showDone(QString("%1 selected · degree %2.").arg(Kit::qs(info.label)).arg(info.degree));
            break;
        }
    }
}

void BoardScreen::showSelected()
{
    QString id = canvas->selected();
    std::string caseId = manager.openCaseId();
    VertexInfo info;
    bool found = false;
    int total = manager.board().vertexCount(caseId);
    for (int i = 0; i < total; ++i) {
        if (manager.board().vertexAt(caseId, i, info) && Kit::qs(info.id) == id) {
            found = true;
            break;
        }
    }
    if (!found) {
        selectedBanner->setText("SELECTED: NONE");
        Kit::setParagraph(selectedMeta, "Click a pin on the board.", Kit::Text::BodySm);
        return;
    }

    QString neighbours;
    std::string neighbourId;
    for (int n = 0; manager.board().neighbourAt(caseId, info.id, n, neighbourId); ++n) {
        if (!neighbours.isEmpty()) {
            neighbours += ", ";
        }
        neighbours += recordName(Kit::qs(neighbourId));
    }
    selectedBanner->setText("SELECTED: " + Kit::qs(info.label).toUpper());
    Kit::setParagraph(selectedMeta,
                      QString("Type: %1 · Degree: %2 · Connected to: %3.")
                          .arg(Kit::qs(info.type))
                          .arg(info.degree)
                          .arg(neighbours.isEmpty() ? QString("none") : neighbours),
                      Kit::Text::BodySm);
}

void BoardScreen::setConnectResult(bool success, const QString& text)
{
    if (text.isEmpty()) {
        connectResult->hide();
        return;
    }
    Kit::setTone(connectResult, success ? "teal" : "error");
    Kit::setParagraph(connectResult, text, Kit::Text::BodySm);
    connectResult->show();
}

void BoardScreen::connectItems(bool add)
{
    QString from = itemA->currentId();
    QString to = itemB->currentId();
    Result result = add ? manager.addLink(Kit::ss(from), Kit::ss(to)) : manager.removeLink(Kit::ss(from), Kit::ss(to));
    if (!result.success) {
        setConnectResult(false, Kit::qs(result.message));
        boardStatus->showError(Kit::qs(result.message));
        return;
    }
    if (add) {
        Sound::play(Sound::Effect::Pin);
    }
    QString keep = canvas->selected();
    canvas->setMostConnected(QString());
    rebuildBoard();
    canvas->setSelected(keep);
    showSelected();
    syncChrome();
    setConnectResult(true, Kit::qs(result.message));
    boardStatus->showDone(Kit::qs(result.message));
}

void BoardScreen::explore(bool depthFirst)
{
    bfsButton->setChecked(!depthFirst);
    dfsButton->setChecked(depthFirst);
    std::string order;
    Result result = manager.exploreBoard(Kit::ss(canvas->selected()), depthFirst, order);
    if (!result.success) {
        exploreChips->clear();
        canvas->setVisitOrder(QString());
        boardStatus->showError(Kit::qs(result.message));
        return;
    }
    exploreChips->setFromList(Kit::qs(order), ", ");
    canvas->setVisitOrder(Kit::qs(order));
    boardStatus->showDone(QString("%1 Reached %2 items (%3).")
                              .arg(Kit::qs(result.message))
                              .arg(exploreChips->chipCount())
                              .arg(depthFirst ? "stack" : "queue"));
}

void BoardScreen::showChain()
{
    std::string path;
    Result result = manager.findConnection(Kit::ss(chainFrom->currentId()), Kit::ss(chainTo->currentId()), path);
    Kit::setTone(chainResult, result.success ? "teal" : "error");
    if (!result.success) {
        canvas->setChain(QString());
        Kit::setParagraph(chainResult, Kit::qs(result.message), Kit::Text::BodySm);
        boardStatus->showError(Kit::qs(result.message));
        return;
    }
    QString shown = Kit::qs(path);
    int links = static_cast<int>(shown.count(" -> "));
    canvas->setChain(shown);
    shown.replace(" -> ", QString(" ") + QChar(0x2192) + " ");
    Kit::setParagraph(chainResult, QString("%1 (%2 %3)").arg(shown).arg(links).arg(links == 1 ? "link" : "links"),
                      Kit::Text::BodySm);
    boardStatus->showDone("Connection found with breadth-first search.");
}

void BoardScreen::showMostConnected()
{
    VertexInfo info;
    Result result = manager.mostConnected(info);
    if (!result.success) {
        canvas->setMostConnected(QString());
        boardStatus->showError(Kit::qs(result.message));
        return;
    }
    canvas->setMostConnected(Kit::qs(info.id));
    selectPin(Kit::qs(info.id));
    boardStatus->showDone(Kit::qs(result.message));
}

void BoardScreen::undoFinished(const QString&, const Result& result)
{
    syncChrome();
    if (result.success) {
        boardStatus->showDone(Kit::qs(result.message));
    } else {
        boardStatus->showError(Kit::qs(result.message));
    }
}
