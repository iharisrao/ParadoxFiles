#include "screens/InvestigationRoomScreen.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>
#include <functional>
#include "widgets/BottomBar.h"
#include "widgets/BrushBanner.h"
#include "widgets/CaseHeader.h"
#include "widgets/Panel.h"
#include "widgets/StatusLine.h"
#include "widgets/UiKit.h"

namespace
{
    const int HOTSPOT_COUNT = 5;
    const char* HOTSPOT_TEXT[HOTSPOT_COUNT] = {
        "PEOPLE FILES", "EVIDENCE BOX", "WITNESS TAPES", "CASE FILE", "INVESTIGATION BOARD"
    };
    const char* HOTSPOT_HINT[HOTSPOT_COUNT] = {
        "Open People Records (singly linked list).",
        "Open Evidence Records (doubly linked list).",
        "Open Witness Interviews (queue, first in first out).",
        "Open the Case File (general tree and binary search tree).",
        "Open the Investigation Board (graph)."
    };
    const char16_t HOTSPOT_ICON[HOTSPOT_COUNT] = {
        Kit::Icon::Group, Kit::Icon::Inventory, Kit::Icon::Tape, Kit::Icon::FolderOpen, Kit::Icon::Hub
    };
    const ScreenId HOTSPOT_SCREEN[HOTSPOT_COUNT] = {
        ScreenId::People, ScreenId::Evidence, ScreenId::Interviews, ScreenId::CaseFileTree, ScreenId::Board
    };
    const double HOTSPOT_SPOT[HOTSPOT_COUNT][2] = {
        {0.10, 0.33}, {0.27, 0.29}, {0.21, 0.75}, {0.51, 0.41}, {0.45, 0.09}
    };
    const char* DESK_HINT = "Select an object on the desk to open its module.";
}

class DeskHotspot : public QAbstractButton
{
public:
    DeskHotspot(char16_t code, const QString& text, QWidget* parent = nullptr)
        : QAbstractButton(parent),
          glyph(code),
          caption(text)
    {
        setText(text);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        setFocusPolicy(Qt::NoFocus);
        int labelWidth = QFontMetrics(Kit::font(Kit::Text::LabelMd)).horizontalAdvance(caption) + 26;
        setFixedSize(qMax(48, labelWidth), 48 + 6 + 26);
    }

    std::function<void(bool)> onHover;

protected:
    void enterEvent(QEnterEvent* event) override
    {
        QAbstractButton::enterEvent(event);
        update();
        if (onHover) {
            onHover(true);
        }
    }

    void leaveEvent(QEvent* event) override
    {
        QAbstractButton::leaveEvent(event);
        update();
        if (onHover) {
            onHover(false);
        }
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        bool hot = underMouse();

        QColor circleFill = Kit::Color::Background;
        circleFill.setAlpha(230);
        painter.setPen(QPen(hot ? Kit::Color::Primary : Kit::Color::Outline, 1));
        painter.setBrush(circleFill);
        painter.drawEllipse(QRectF(0.5, 0.5, 47, 47));
        painter.setFont(Kit::iconFont(24));
        painter.setPen(hot ? Kit::Color::Primary : Kit::Color::OnSurface);
        painter.drawText(QRect(0, 0, 48, 48), Qt::AlignCenter, QString(QChar(glyph)));

        QFont font = Kit::font(Kit::Text::LabelMd);
        QRect box(0, 54, QFontMetrics(font).horizontalAdvance(caption) + 26, 26);
        QColor boxFill = Kit::Color::Background;
        boxFill.setAlpha(242);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.fillRect(box, hot ? Kit::Color::Primary : boxFill);
        painter.setPen(hot ? Kit::Color::Primary : Kit::Color::Outline);
        painter.drawRect(box.adjusted(0, 0, -1, -1));
        painter.setFont(font);
        painter.setPen(hot ? Kit::Color::Background : Kit::Color::OnSurface);
        painter.drawText(box, Qt::AlignCenter, caption);
    }

private:
    char16_t glyph;
    QString caption;
};

class DeskView : public QWidget
{
public:
    explicit DeskView(QWidget* parent = nullptr)
        : QWidget(parent),
          source(":/assets/backgrounds/bg_desk.jpg")
    {
        setMinimumSize(420, 300);
        for (int i = 0; i < HOTSPOT_COUNT; ++i) {
            spots[i] = new DeskHotspot(HOTSPOT_ICON[i], HOTSPOT_TEXT[i], this);
        }
    }

    DeskHotspot* spot(int index) const
    {
        return spots[index];
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        cover = source.isNull() ? QPixmap() : source.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QRect image = imageRect();
        for (int i = 0; i < HOTSPOT_COUNT; ++i) {
            int spotX = image.left() + static_cast<int>(HOTSPOT_SPOT[i][0] * image.width()) - 24;
            int spotY = image.top() + static_cast<int>(HOTSPOT_SPOT[i][1] * image.height()) - 24;
            spotX = qBound(12, spotX, qMax(12, width() - spots[i]->width() - 12));
            spotY = qBound(12, spotY, qMax(12, height() - spots[i]->height() - 12));
            spots[i]->move(spotX, spotY);
        }
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), Kit::Color::Surface);
        if (!cover.isNull()) {
            QRect image = imageRect();
            painter.setOpacity(0.8);
            painter.drawPixmap(image.topLeft(), cover);
            painter.setOpacity(1.0);
        }
        QColor shade = Kit::Color::Background;
        shade.setAlpha(89);
        painter.fillRect(rect(), shade);
    }

private:
    QRect imageRect() const
    {
        if (cover.isNull()) {
            return rect();
        }
        return QRect((width() - cover.width()) / 2, (height() - cover.height()) / 2, cover.width(), cover.height());
    }

    QPixmap source;
    QPixmap cover;
    DeskHotspot* spots[HOTSPOT_COUNT];
};

InvestigationRoomScreen::InvestigationRoomScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent)
{
    setBackTarget(ScreenId::CaseIntro);
    setBackground(":/assets/backgrounds/bg_office.jpg", 0.35);

    header = new CaseHeader(manager, ScreenId::InvestigationRoom);
    connect(header, &CaseHeader::tabClicked, this, [this](ScreenId screen) { emit navigateTo(screen); });

    QLabel* title = Kit::label("INVESTIGATION ROOM", Kit::Text::Display);
    subtitle = Kit::label(QString(), Kit::Text::Title, "muted");
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(title);
    titleBlock->addWidget(subtitle);

    QHBoxLayout* panels = new QHBoxLayout;
    panels->setSpacing(24);
    panels->addWidget(buildDesk(), 8);
    panels->addWidget(buildStatusPanel(), 4);

    bottom = new BottomBar(true);
    connect(bottom, &BottomBar::backClicked, this, [this]() { goBack(); });
    connect(bottom, &BottomBar::undoClicked, this, [this]() { performUndo(); });

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 22, 32, 14);
    page->setSpacing(18);
    page->addWidget(header);
    page->addLayout(titleBlock);
    page->addLayout(panels, 1);
    page->addWidget(bottom);
}

QWidget* InvestigationRoomScreen::buildDesk()
{
    Panel* panel = new Panel;
    desk = new DeskView;

    QFrame* strip = new QFrame;
    strip->setProperty("look", "panel");
    strip->setAttribute(Qt::WA_StyledBackground);
    deskStatus = new StatusLine;
    QHBoxLayout* stripLayout = new QHBoxLayout(strip);
    stripLayout->setContentsMargins(24, 0, 24, 10);
    stripLayout->addWidget(deskStatus);

    for (int i = 0; i < HOTSPOT_COUNT; ++i) {
        DeskHotspot* spot = desk->spot(i);
        spot->onHover = [this, i](bool entered) {
            deskStatus->showDone(entered ? QString(HOTSPOT_HINT[i]) : QString(DESK_HINT));
        };
        ScreenId target = HOTSPOT_SCREEN[i];
        connect(spot, &QAbstractButton::clicked, this, [this, target]() { emit navigateTo(target); });
    }

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    layout->addWidget(desk, 1);
    layout->addWidget(strip);
    return panel;
}

QWidget* InvestigationRoomScreen::statusRow(const QString& caption, QLabel* value, bool underline)
{
    QWidget* row = new QWidget;
    QVBoxLayout* column = new QVBoxLayout(row);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(8);
    QHBoxLayout* line = new QHBoxLayout;
    line->setSpacing(12);
    line->addWidget(Kit::label(caption, Kit::Text::LabelMd, "muted"));
    line->addStretch();
    line->addWidget(value);
    column->addLayout(line);
    if (underline) {
        column->addWidget(Kit::divider());
    }
    return row;
}

QWidget* InvestigationRoomScreen::buildStatusPanel()
{
    Panel* panel = new Panel;

    peopleValue = Kit::label(QString(), Kit::Text::BodyMd);
    evidenceValue = Kit::label(QString(), Kit::Text::BodyMd);
    waitingValue = Kit::label(QString(), Kit::Text::BodyMd, "teal");
    linksValue = Kit::label(QString(), Kit::Text::BodyMd);
    lastValue = Kit::label(QString(), Kit::Text::BodySm);
    lastValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QVBoxLayout* rows = new QVBoxLayout;
    rows->setSpacing(16);
    rows->addWidget(statusRow("PEOPLE", peopleValue, true));
    rows->addWidget(statusRow("EVIDENCE", evidenceValue, true));
    rows->addWidget(statusRow("WITNESSES WAITING", waitingValue, true));
    rows->addWidget(statusRow("BOARD LINKS", linksValue, true));
    rows->addWidget(statusRow("LAST ACTION", lastValue, false));

    conclusionButton = Kit::button("SUBMIT CONCLUSION", "primary", Kit::Text::LabelLg);
    connect(conclusionButton, &QPushButton::clicked, this, [this]() { emit navigateTo(ScreenId::Conclusion); });
    caseStatus = new StatusLine;

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(24);
    layout->addWidget(new BrushBanner("CASE STATUS"));
    layout->addLayout(rows);
    layout->addStretch();
    layout->addWidget(conclusionButton);
    layout->addWidget(caseStatus);
    return panel;
}

bool InvestigationRoomScreen::showsUndo() const
{
    return true;
}

void InvestigationRoomScreen::syncChrome()
{
    header->refresh();
    bottom->setLastAction(Kit::qs(manager.lastActionLabel()), manager.canUndo());

    std::string caseId = manager.openCaseId();
    peopleValue->setText(QString::number(manager.people().count(caseId)));
    evidenceValue->setText(QString::number(manager.evidence().count(caseId)));
    waitingValue->setText(QString::number(manager.interviewQueue().size()));
    linksValue->setText(QString::number(manager.board().edgeCount(caseId)));
    QString last = Kit::qs(manager.lastActionLabel());
    lastValue->setText(last.isEmpty() ? QString("None") : "\"" + last + "\"");
}

void InvestigationRoomScreen::refresh()
{
    bool open = manager.hasOpenCase();
    subtitle->setText(open ? QString("CASE FILE %1").arg(Kit::digitsOf(manager.openCaseId())) : QString("NO CASE OPEN"));
    conclusionButton->setEnabled(open);
    syncChrome();
    if (open) {
        deskStatus->showDone(DESK_HINT);
        caseStatus->showDone(QString("Case %1 active.").arg(Kit::qs(manager.openCaseId())));
    } else {
        deskStatus->showError("Open a case from the Case Archives first.");
        caseStatus->showError("No case is open.");
    }
    BaseScreen::refresh();
}

void InvestigationRoomScreen::undoFinished(const QString&, const Result& result)
{
    syncChrome();
    if (result.success) {
        caseStatus->showDone(Kit::qs(result.message));
    } else {
        caseStatus->showError(Kit::qs(result.message));
    }
}
