#include "widgets/BrushBanner.h"

#include <QPainter>
#include <QPainterPath>
#include "widgets/UiKit.h"

namespace
{
    const int POINT_COUNT = 22;
    const double EDGE[POINT_COUNT][2] = {
        {0, 6}, {3, 2}, {12, 5}, {24, 1}, {38, 4}, {52, 1}, {68, 5}, {82, 2}, {94, 5}, {100, 2},
        {99, 38}, {100, 72}, {98, 96}, {86, 93}, {72, 98}, {56, 94}, {41, 99}, {26, 94}, {11, 98},
        {2, 93}, {0, 97}, {1, 52}
    };
}

BrushBanner::BrushBanner(const QString& text, QWidget* parent)
    : QWidget(parent),
      mainText(text),
      compact(false)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void BrushBanner::setText(const QString& text)
{
    mainText = text;
    update();
}

void BrushBanner::setSideText(const QString& text)
{
    sideText = text;
    update();
}

void BrushBanner::setCompact(bool value)
{
    compact = value;
    updateGeometry();
    update();
}

QSize BrushBanner::sizeHint() const
{
    return QSize(320, compact ? 32 : 48);
}

QSize BrushBanner::minimumSizeHint() const
{
    return QSize(120, compact ? 32 : 48);
}

void BrushBanner::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QPainterPath shape;
    for (int i = 0; i < POINT_COUNT; ++i) {
        QPointF point(EDGE[i][0] / 100.0 * width(), EDGE[i][1] / 100.0 * height());
        if (i == 0) {
            shape.moveTo(point);
        } else {
            shape.lineTo(point);
        }
    }
    shape.closeSubpath();
    painter.fillPath(shape, Kit::Color::Primary);

    QRect area = rect().adjusted(compact ? 16 : 24, 0, compact ? -16 : -24, 0);
    painter.setPen(Kit::Color::Background);

    int sideWidth = 0;
    if (!sideText.isEmpty()) {
        QFont side = Kit::font(Kit::Text::LabelMd);
        painter.setFont(side);
        sideWidth = QFontMetrics(side).horizontalAdvance(sideText) + 16;
        painter.drawText(area, Qt::AlignRight | Qt::AlignVCenter, sideText);
    }

    QFont font = Kit::font(compact ? Kit::Text::Title : Kit::Text::Banner);
    painter.setFont(font);
    QRect textArea = area.adjusted(0, 0, -sideWidth, 0);
    QString shown = QFontMetrics(font).elidedText(mainText, Qt::ElideRight, textArea.width());
    painter.drawText(textArea, Qt::AlignLeft | Qt::AlignVCenter, shown);
}
