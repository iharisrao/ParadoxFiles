#include "widgets/CaseHeader.h"

#include <QPushButton>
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

class StepDots : public QWidget
{
public:
    explicit StepDots(QWidget* parent = nullptr)
        : QWidget(parent),
          done(0),
          total(5)
    {
        setFixedSize(5 * 22, 14);
    }

    void setProgress(int finished, int count)
    {
        done = finished;
        total = count;
        setFixedSize(count * 22, 14);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        for (int i = 0; i < total; ++i) {
            QRectF dot(i * 22 + 4, 2, 10, 10);
            if (i < done) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(Kit::Color::Primary);
            } else if (i == done) {
                painter.setPen(QPen(Kit::Color::Primary, 2));
                painter.setBrush(Qt::NoBrush);
            } else {
                painter.setPen(QPen(Kit::Color::Outline, 1.5));
                painter.setBrush(Qt::NoBrush);
            }
            painter.drawEllipse(dot);
        }
    }

private:
    int done;
    int total;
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
    const int STEP_COUNT = 5;
    const ScreenId STEP_SCREENS[STEP_COUNT] = {
        ScreenId::Evidence, ScreenId::People, ScreenId::Interviews, ScreenId::Board, ScreenId::Conclusion
    };
    const char* const STEP_TEXT[STEP_COUNT] = {
        "Open the evidence box and study every clue.",
        "Read the people files. Who had a reason?",
        "Call the witnesses into the interrogation room.",
        "Pin the clues on the corkboard and follow the red string.",
        "You have enough. Name the culprit."
    };
    bool visited[SCREEN_COUNT] = {};
    std::string visitedCase;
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

    activeScreen = active;
    goTarget = ScreenId::Evidence;
    QHBoxLayout* centre = new QHBoxLayout;
    centre->setSpacing(14);
    QVBoxLayout* objective = new QVBoxLayout;
    objective->setSpacing(4);
    QHBoxLayout* stepRow = new QHBoxLayout;
    stepRow->setSpacing(12);
    stepLabel = Kit::label(QString(), Kit::Text::LabelMd, "teal");
    dots = new StepDots;
    stepRow->addWidget(stepLabel);
    stepRow->addWidget(dots, 0, Qt::AlignVCenter);
    stepRow->addStretch();
    objectiveText = Kit::label(QString(), Kit::Text::Heading);
    objective->addStretch();
    objective->addLayout(stepRow);
    objective->addWidget(objectiveText);
    objective->addStretch();
    goButton = Kit::button("GO  ▶", "primary", Kit::Text::LabelLg);
    goButton->setMinimumSize(150, 44);
    connect(goButton, &QPushButton::clicked, this, [this]() {
        if (goTarget != activeScreen) {
            emit tabClicked(goTarget);
        }
    });
    deskButton = Kit::button("◀  DESK", "secondary");
    deskButton->setMinimumHeight(44);
    deskButton->setVisible(active != ScreenId::InvestigationRoom);
    connect(deskButton, &QPushButton::clicked, this, [this]() { emit tabClicked(ScreenId::InvestigationRoom); });
    centre->addWidget(deskButton, 0, Qt::AlignVCenter);
    centre->addSpacing(10);
    centre->addLayout(objective, 1);
    centre->addWidget(goButton, 0, Qt::AlignVCenter);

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
    } else {
        caseLine->setText("NO ACTIVE CASE");
    }

    int people = manager.people().count(caseId);
    int evidence = manager.evidence().count(caseId);
    if (visitedCase != caseId) {
        visitedCase = caseId;
        for (int i = 0; i < SCREEN_COUNT; ++i) {
            visited[i] = false;
        }
    }
    visited[static_cast<int>(activeScreen)] = true;
    int witnesses = 0;
    int interviewed = 0;
    for (int i = 0; i < people; ++i) {
        Person person;
        if (manager.people().getAt(caseId, i, person) && person.type == "Witness") {
            ++witnesses;
            if (person.interviewed) {
                ++interviewed;
            }
        }
    }
    bool finished[STEP_COUNT] = {
        visited[static_cast<int>(ScreenId::Evidence)],
        visited[static_cast<int>(ScreenId::People)],
        interviewed >= witnesses,
        visited[static_cast<int>(ScreenId::Board)],
        false
    };
    int step = 0;
    while (step < STEP_COUNT - 1 && finished[step]) {
        ++step;
    }
    goTarget = STEP_SCREENS[step];
    stepLabel->setText(QString("OBJECTIVE · STEP %1 OF %2").arg(step + 1).arg(STEP_COUNT));
    QString text = STEP_TEXT[step];
    if (step == 2 && witnesses > 0) {
        text += QString("  (%1 of %2 done)").arg(interviewed).arg(witnesses);
    }
    objectiveText->setText(text);
    dots->setProgress(step, STEP_COUNT);
    bool here = goTarget == activeScreen;
    goButton->setText(here ? "YOU ARE HERE" : "GO  ▶");
    goButton->setEnabled(!here);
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
