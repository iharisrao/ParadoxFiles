#include "widgets/Portrait.h"

#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include "widgets/UiKit.h"

Portrait::Portrait(QWidget* parent)
    : QWidget(parent),
      isSuspect(false)
{
    setFixedSize(260, 330);
}

void Portrait::setPerson(const QString& personId, const QString& name, bool suspect)
{
    id = personId;
    caption = name;
    isSuspect = suspect;
    update();
}

QPixmap Portrait::photoFor(const QString& personId)
{
    QPixmap photo(":/assets/portraits/" + personId + ".png");
    if (photo.isNull()) {
        photo = QPixmap(":/assets/portraits/" + personId + ".jpg");
    }
    return photo;
}

void Portrait::paint(QPainter& painter, const QRect& area, const QString& personId, bool suspect)
{
    painter.save();
    painter.setClipRect(area);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QColor rim = suspect ? Kit::Color::Error : Kit::Color::Primary;
    QRadialGradient light(QPointF(area.center().x(), area.top() + area.height() * 0.35), area.width() * 0.9);
    QColor glow = rim;
    glow.setAlpha(90);
    light.setColorAt(0.0, glow);
    light.setColorAt(1.0, QColor(0x0A, 0x08, 0x06));
    painter.fillRect(area, light);

    QPixmap photo = photoFor(personId);
    if (!photo.isNull()) {
        QPixmap cover = photo.scaled(area.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        painter.restore();
        return;
    }

    QColor rim = suspect ? Kit::Color::Error : Kit::Color::Primary;
    QRadialGradient light(QPointF(area.center().x(), area.top() + area.height() * 0.35), area.width() * 0.9);
    QColor glow = rim;
    glow.setAlpha(90);
    light.setColorAt(0.0, glow);
    light.setColorAt(1.0, QColor(0x0A, 0x0E, 0x12));
    painter.fillRect(area, light);

    double w = area.width();
    double h = area.height();
    double cx = area.left() + w / 2.0;
    double headR = w * 0.2;
    double headY = area.top() + h * 0.4;

    QPainterPath body;
    body.moveTo(area.left() + w * 0.08, area.bottom() + 1);
    body.cubicTo(area.left() + w * 0.1, headY + headR * 1.6, cx - headR * 1.6, headY + headR * 1.15, cx, headY + headR * 1.15);
    body.cubicTo(cx + headR * 1.6, headY + headR * 1.15, area.right() - w * 0.1, headY + headR * 1.6, area.right() - w * 0.08, area.bottom() + 1);
    body.closeSubpath();
    QPainterPath head;
    head.addEllipse(QPointF(cx, headY), headR * 0.86, headR);
    QPainterPath figure = body.united(head);

    painter.setRenderHint(QPainter::Antialiasing);
    QColor edge = rim;
    edge.setAlpha(200);
    painter.setPen(QPen(edge, qMax(1.5, w / 90.0)));
    painter.setBrush(QColor(0x05, 0x08, 0x0B));
    painter.drawPath(figure);

    painter.setPen(Qt::NoPen);
    QColor mark = rim;
    mark.setAlpha(170);
    painter.setPen(mark);
    QFont font = Kit::font(Kit::Text::Display);
    font.setPixelSize(qMax(10, static_cast<int>(headR * 1.1)));
    painter.setFont(font);
    painter.drawText(QRectF(cx - headR, headY - headR, headR * 2, headR * 2), Qt::AlignCenter, "?");
    painter.restore();
}

void Portrait::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRect paper = rect().adjusted(4, 4, -4, -4);
    painter.fillRect(paper.translated(3, 4), QColor(0, 0, 0, 120));
    painter.fillRect(paper, QColor(0xEE, 0xE9, 0xDD));
    QRect photo = paper.adjusted(14, 14, -14, -58);
    paint(painter, photo, id, isSuspect);
    painter.setPen(QColor(0x2A, 0x2A, 0x2A));
    QFont ink = Kit::font(Kit::Text::BodyMd);
    ink.setPixelSize(18);
    painter.setFont(ink);
    painter.drawText(QRect(paper.left(), photo.bottom() + 6, paper.width(), 46), Qt::AlignCenter, caption);
}
