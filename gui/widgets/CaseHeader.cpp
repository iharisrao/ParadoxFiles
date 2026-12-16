#include "widgets/CaseHeader.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include "widgets/UiKit.h"

class DetectiveBadge : public QWidget
{
public:
    explicit DetectiveBadge(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setFixedSize(48, 48);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QColor fill = Kit::Color::Surface;
        fill.setAlpha(217);
        QColor ring = Kit::Color::Primary;
        ring.setAlpha(153);
        painter.setPen(QPen(ring, 1));
        painter.setBrush(fill);
        painter.drawEllipse(QRectF(0.5, 0.5, 47, 47));

        painter.translate(4, 4);
        painter.scale(40.0 / 48.0, 40.0 / 48.0);
        painter.setPen(Qt::NoPen);
        QColor teal = Kit::Color::Primary;

        QPainterPath brim;
        brim.moveTo(12, 18);
        brim.cubicTo(16, 13, 32, 13, 36, 18);
        brim.lineTo(40, 20);
        brim.lineTo(36, 22);
        brim.lineTo(12, 22);
        brim.lineTo(8, 20);
        brim.closeSubpath();
        painter.setOpacity(0.9);
        painter.fillPath(brim, teal);

        QPainterPath crown;
        crown.moveTo(16, 17);
        crown.lineTo(18, 10);
        crown.cubicTo(19, 8, 29, 8, 30, 10);
        crown.lineTo(32, 17);
        crown.closeSubpath();
        painter.setOpacity(1.0);
        painter.fillPath(crown, teal);

        painter.setOpacity(0.85);
        painter.setBrush(teal);
        painter.drawEllipse(QPointF(24, 25), 5, 5);

        QPainterPath body;
        body.moveTo(11, 42);
        body.cubicTo(12, 35, 17, 31, 24, 31);
        body.cubicTo(31, 31, 36, 35, 37, 42);
        body.closeSubpath();
        painter.fillPath(body, teal);
    }
};

class HeaderTab : public QAbstractButton
{
public:
    HeaderTab(char16_t code, const QString& caption, QWidget* parent = nullptr)
        : QAbstractButton(parent),
        glyph(code),
        captionText(caption),
        count(-1),
        active(false)
    {
        setAttribute(Qt::WA_Hover);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
    }

    void setCount(int value)
    {
        count = value;
        update();
    }

    void setActive(bool value)
    {
        active = value;
        setCursor(value ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update();
    }

    QSize sizeHint() const override
    {
        int captionWidth = QFontMetrics(Kit::font(Kit::Text::LabelSm)).horizontalAdvance(captionText);
        return QSize(qMax(56, captionWidth + 4), 70);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        bool hovered = underMouse() && !active;

        QRectF circle(width() / 2.0 - 22, 5, 44, 44);
        QColor fill = Kit::Color::Surface;
        fill.setAlpha(217);
        QColor border = hovered ? Kit::Color::Primary : Kit::Color::Outline;
        QColor iconColor = hovered ? Kit::Color::Primary : Kit::Color::OnSurface;
        if (active) {
            fill = Kit::Color::Primary;
            border = Kit::Color::Primary;
            iconColor = Kit::Color::Background;
        }
        painter.setPen(QPen(border, 1));
        painter.setBrush(fill);
        painter.drawEllipse(circle.adjusted(0.5, 0.5, -0.5, -0.5));

        painter.setFont(Kit::iconFont(20));
        painter.setPen(iconColor);
        painter.drawText(circle, Qt::AlignCenter, QString(QChar(glyph)));

        if (count >= 0) {
            QFont badgeFont = Kit::font(Kit::Text::LabelSm);
            badgeFont.setItalic(false);
            QString number = QString::number(count);
            qreal badgeWidth = qMax(20, QFontMetrics(badgeFont).horizontalAdvance(number) + 10);
            QRectF badge(circle.right() + 4 - badgeWidth, circle.top() - 4, badgeWidth, 20);
            painter.setPen(QPen(Kit::Color::Background, 1));
            painter.setBrush(Kit::Color::Primary);
            painter.drawRoundedRect(badge.adjusted(0.5, 0.5, -0.5, -0.5), 9.5, 9.5);
            painter.setFont(badgeFont);
            painter.setPen(Kit::Color::Background);
            painter.drawText(badge, Qt::AlignCenter, number);
        }

        painter.setFont(Kit::font(Kit::Text::LabelSm));
        QColor captionColor = Kit::Color::OnSurfaceVariant;
        if (active) {
            captionColor = Kit::Color::Primary;
        }
        else if (hovered) {
            captionColor = Kit::Color::OnSurface;
        }
        painter.setPen(captionColor);
        painter.drawText(QRect(0, 52, width(), 18), Qt::AlignHCenter | Qt::AlignVCenter, captionText);
    }

private:
    char16_t glyph;
    QString captionText;
    int count;
    bool active;
};

class CaseGauge : public QWidget
{
public:
    explicit CaseGauge(QWidget* parent = nullptr)
        : QWidget(parent),
        value(0),
        fraction(0.0)
    {
        setFixedSize(48, 48);
    }

    void setValue(int number, double part)
    {
        value = number;
        fraction = qBound(0.0, part, 1.0);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QRectF ring(48.0 / 44.0 * 4, 48.0 / 44.0 * 4, 48.0 / 44.0 * 36, 48.0 / 44.0 * 36);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Kit::Color::Outline, 3.3));
        painter.drawEllipse(ring);

        if (fraction > 0.0) {
            QPen arc(Kit::Color::Primary, 3.3);
            arc.setCapStyle(Qt::RoundCap);
            painter.setPen(arc);
            painter.drawArc(ring, 90 * 16, -static_cast<int>(fraction * 360 * 16));
        }

        painter.setFont(Kit::font(Kit::Text::LabelSm));
        painter.setPen(Kit::Color::Primary);
        painter.drawText(rect(), Qt::AlignCenter, QString::number(value));
    }

private:
    int value;
    double fraction;
};

namespace
{
    const ScreenId TAB_SCREENS[HEADER_TAB_COUNT] = {
        ScreenId::InvestigationRoom, ScreenId::People, ScreenId::Evidence,
        ScreenId::Interviews, ScreenId::CaseFileTree, ScreenId::Board
    };
    const char16_t TAB_ICONS[HEADER_TAB_COUNT] = {
        Kit::Icon::MeetingRoom, Kit::Icon::Group, Kit::Icon::FolderOpen,
        Kit::Icon::VoiceOver, Kit::Icon::AccountTree, Kit::Icon::Hub
    };
    const char* TAB_CAPTIONS[HEADER_TAB_COUNT] = {
        "INVESTIGATION ROOM", "PEOPLE", "EVIDENCE", "INTERVIEWS", "CASE FILE TREE", "INVESTIGATION BOARD"
    };
}

CaseHeader::CaseHeader(CaseManager& caseManager, ScreenId active, QWidget* parent)
    : QWidget(parent),
    manager(caseManager)
{
    QHBoxLayout* left = new QHBoxLayout;
    left->setSpacing(16);
    left->addWidget(new DetectiveBadge);
    QVBoxLayout* names = new QVBoxLayout;
    names->setSpacing(0);
    QLabel* rank = Kit::label("DETECTIVE", Kit::Text::LabelLg);
    QFont rankFont = rank->font();
    rankFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.8);
    rank->setFont(rankFont);
    caseLine = Kit::label(QString(), Kit::Text::LabelSm, "muted");
    names->addStretch();
    names->addWidget(rank);
    names->addWidget(caseLine);
    names->addStretch();
    left->addLayout(names, 1);

    QHBoxLayout* centre = new QHBoxLayout;
    centre->setSpacing(16);
    centre->addStretch();
    for (int i = 0; i < HEADER_TAB_COUNT; ++i) {
        tabs[i] = new HeaderTab(TAB_ICONS[i], TAB_CAPTIONS[i]);
        tabs[i]->setActive(TAB_SCREENS[i] == active);
        ScreenId target = TAB_SCREENS[i];
        connect(tabs[i], &QAbstractButton::clicked, this, [this, target, active]() {
            if (target != active) {
                emit tabClicked(target);
            }
            });
        centre->addWidget(tabs[i]);
    }
    centre->addStretch();

    QHBoxLayout* right = new QHBoxLayout;
    right->setSpacing(16);
    QVBoxLayout* counts = new QVBoxLayout;
    counts->setSpacing(0);
    countsLine = Kit::label(QString(), Kit::Text::LabelMd);
    countsLine->setAlignment(Qt::AlignRight);
    QLabel* index = Kit::label("CASE FILE INDEX", Kit::Text::LabelSm, "muted");
    index->setAlignment(Qt::AlignRight);
    counts->addStretch();
    counts->addWidget(countsLine);
    counts->addWidget(index);
    counts->addStretch();
    right->addStretch();
    right->addLayout(counts);
    gauge = new CaseGauge;
    right->addWidget(gauge);

    QHBoxLayout* row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(16);
    row->addLayout(left, 3);
    row->addLayout(centre, 6);
    row->addLayout(right, 3);

    QVBoxLayout* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(14);
    column->addLayout(row);
    column->addWidget(Kit::divider());

    refresh();
}

void CaseHeader::refresh()
{
    std::string caseId = manager.openCaseId();
    CaseRecord record;
    if (manager.hasOpenCase() && manager.cases().searchCase(caseId, record)) {
        caseLine->setText(QString("ACTIVE CASE: %1 - %2").arg(Kit::qs(record.caseId), Kit::qs(record.title).toUpper()));
    }
    else {
        caseLine->setText("NO ACTIVE CASE");
    }

    int people = manager.people().count(caseId);
    int evidence = manager.evidence().count(caseId);
    tabs[1]->setCount(people);
    tabs[2]->setCount(evidence);
    tabs[3]->setCount(manager.interviewQueue().size());
    countsLine->setText(QString("EVIDENCE %1 · PEOPLE %2").arg(evidence).arg(people));

    int total = manager.board().vertexCount(caseId);
    int linked = 0;
    for (int i = 0; i < total; ++i) {
        VertexInfo info;
        if (manager.board().vertexAt(caseId, i, info) && info.degree > 0) {
            ++linked;
        }
    }
    gauge->setValue(people + evidence, total > 0 ? static_cast<double>(linked) / total : 0.0);
}