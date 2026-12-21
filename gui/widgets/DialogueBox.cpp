#include "widgets/DialogueBox.h"

#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include "widgets/Sound.h"
#include "widgets/UiKit.h"

namespace
{
    const int PLATE_ROOM = 20;
}

DialogueBox::DialogueBox(QWidget* parent)
    : QWidget(parent),
      shown(0),
      dangerTone(false),
      blinkOn(true)
{
    setCursor(Qt::PointingHandCursor);
    typer = new QTimer(this);
    typer->setInterval(24);
    connect(typer, &QTimer::timeout, this, [this]() { typeStep(); });
    blinker = new QTimer(this);
    blinker->setInterval(450);
    connect(blinker, &QTimer::timeout, this, [this]() {
        blinkOn = !blinkOn;
        update();
    });
    blinker->start();
}

void DialogueBox::say(const QString& speaker, const QString& line, const QString& note, bool danger)
{
    speakerText = speaker;
    fullLine = line;
    noteText = note;
    dangerTone = danger;
    shown = 0;
    typer->start();
    update();
}

void DialogueBox::showIdle(const QString& line)
{
    typer->stop();
    speakerText.clear();
    fullLine = line;
    noteText.clear();
    shown = static_cast<int>(line.size());
    update();
}

bool DialogueBox::typing() const
{
    return typer->isActive();
}

void DialogueBox::finish()
{
    typer->stop();
    shown = static_cast<int>(fullLine.size());
    update();
}

void DialogueBox::typeStep()
{
    shown = qMin(shown + 1, static_cast<int>(fullLine.size()));
    if (shown % 3 == 0 && shown > 0 && !fullLine.at(shown - 1).isSpace()) {
        Sound::play(Sound::Effect::Tick);
    }
    if (shown >= fullLine.size()) {
        typer->stop();
    }
    update();
}

void DialogueBox::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && onClicked) {
        onClicked();
    }
}

void DialogueBox::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRectF box = QRectF(rect()).adjusted(0.5, PLATE_ROOM + 0.5, -0.5, -0.5);
    QColor gold(0xD9, 0xA4, 0x41);
    QColor red(0xD2, 0x45, 0x36);
    QColor accent = dangerTone ? red : gold;
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 120));
    painter.drawRoundedRect(box.translated(4, 6), 8, 8);
    painter.setBrush(QColor(14, 11, 9, 236));
    painter.setPen(QPen(accent, 1.5));
    painter.drawRoundedRect(box, 8, 8);
    painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 60), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(box.adjusted(5, 5, -5, -5), 5, 5);

    if (!speakerText.isEmpty()) {
        QFont plateFont = Kit::font(Kit::Text::LabelLg);
        int plateWidth = QFontMetrics(plateFont).horizontalAdvance(speakerText) + 36;
        QRectF plate(26, 2, plateWidth, 36);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        QPolygonF tab;
        tab << plate.topLeft() + QPointF(6, 0) << plate.topRight() << plate.bottomRight() - QPointF(6, 0) << plate.bottomLeft();
        painter.drawPolygon(tab);
        painter.setFont(plateFont);
        painter.setPen(QColor(0x0E, 0x0B, 0x09));
        painter.drawText(plate, Qt::AlignCenter, speakerText);
    }

    QFont lineFont = Kit::font(Kit::Text::BodyMd);
    lineFont.setPixelSize(qBound(17, height() / 8, 24));
    painter.setFont(lineFont);
    painter.setPen(QColor(0xF0, 0xE6, 0xD2));
    QRectF textArea = box.adjusted(34, speakerText.isEmpty() ? 22 : 30, -60, noteText.isEmpty() ? -22 : -46);
    painter.drawText(textArea, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, fullLine.left(shown));

    if (!noteText.isEmpty()) {
        QFont noteFont = Kit::font(Kit::Text::LabelSm);
        painter.setFont(noteFont);
        painter.setPen(QColor(0xA8, 0x98, 0x82));
        painter.drawText(QRectF(box.left() + 34, box.bottom() - 38, box.width() - 120, 24), Qt::AlignLeft | Qt::AlignVCenter, noteText);
    }
    if (!typer->isActive() && blinkOn && !fullLine.isEmpty()) {
        QPolygonF arrow;
        QPointF tip(box.right() - 30, box.bottom() - 18);
        arrow << tip << tip + QPointF(-9, -12) << tip + QPointF(9, -12);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        painter.drawPolygon(arrow);
    }
}
