#include "widgets/SceneStage.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QTimer>
#include <cmath>
#include "widgets/Portrait.h"
#include "widgets/UiKit.h"

namespace
{
    const double ENTER_MS = 750.0;
    const double LEAVE_MS = 380.0;
    const double PI = 3.14159265358979;

    double easeOut(double t)
    {
        double clamped = qBound(0.0, t, 1.0);
        return 1.0 - (1.0 - clamped) * (1.0 - clamped) * (1.0 - clamped);
    }
}

SceneStage::SceneStage(Mode stageMode, QWidget* parent)
    : QWidget(parent),
      mode(stageMode),
      overlay(nullptr),
      overlayHeight(0),
      actorSuspect(false),
      present(false),
      leaving(false),
      enterAt(0),
      leaveAt(0)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(480, 360);
    ticker = new QTimer(this);
    ticker->setInterval(16);
    connect(ticker, &QTimer::timeout, this, [this]() { tick(); });
    clock.start();
}

void SceneStage::setBackdrop(const QString& path)
{
    backdrop = QPixmap(path);
    backdropScaled = QPixmap();
    update();
}

void SceneStage::setOverlay(QWidget* widget, int height)
{
    overlay = widget;
    overlayHeight = height;
    overlay->setParent(this);
    overlay->raise();
    resizeEvent(nullptr);
}

void SceneStage::enter(const QString& key, bool suspect)
{
    actorKey = key;
    actorSuspect = suspect;
    present = true;
    leaving = false;
    enterAt = clock.elapsed();
    update();
}

void SceneStage::leave(const std::function<void()>& done)
{
    if (!present || leaving) {
        if (!leaving && done) {
            done();
        }
        return;
    }
    leaving = true;
    leaveAt = clock.elapsed();
    afterLeave = done;
}

void SceneStage::clearActor()
{
    present = false;
    leaving = false;
    afterLeave = nullptr;
    update();
}

bool SceneStage::hasActor() const
{
    return present && !leaving;
}

void SceneStage::tick()
{
    if (leaving && static_cast<double>(clock.elapsed() - leaveAt) > LEAVE_MS) {
        leaving = false;
        present = false;
        std::function<void()> next = afterLeave;
        afterLeave = nullptr;
        if (next) {
            next();
        }
    }
    update();
}

void SceneStage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    ticker->start();
}

void SceneStage::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    ticker->stop();
}

void SceneStage::resizeEvent(QResizeEvent* event)
{
    if (event != nullptr) {
        QWidget::resizeEvent(event);
    }
    backdropScaled = QPixmap();
    if (overlay != nullptr) {
        int side = qMax(24, width() / 16);
        overlay->setGeometry(side, height() - overlayHeight - 18, width() - side * 2, overlayHeight);
    }
}

QRectF SceneStage::actorBox() const
{
    if (mode == Mode::Spotlight) {
        double figureHeight = height() * 0.8;
        double figureWidth = figureHeight * 0.79;
        double centre = width() * 0.3;
        double floor = height() - overlayHeight * 0.45;
        return QRectF(centre - figureWidth / 2.0, floor - figureHeight, figureWidth, figureHeight);
    }
    double tableTop = height() * 0.64;
    double figureHeight = height() * 0.55;
    double figureWidth = figureHeight * 0.79;
    return QRectF(width() / 2.0 - figureWidth / 2.0, tableTop - figureHeight * 0.72, figureWidth, figureHeight);
}

void SceneStage::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    double now = static_cast<double>(clock.elapsed());
    if (mode == Mode::Spotlight) {
        paintSpotlightRoom(painter);
        paintActor(painter, now);
    } else {
        double flicker = 0.93 + 0.05 * std::sin(now / 210.0) + 0.02 * std::sin(now / 37.0);
        if (static_cast<long long>(now / 90.0) % 61 == 0) {
            flicker *= 0.7;
        }
        paintInterrogationRoom(painter, flicker);
        paintActor(painter, now);
        paintTable(painter);
        paintLampLight(painter, flicker);
    }
    QRadialGradient vignette(QPointF(width() / 2.0, height() / 2.0), qMax(width(), height()) * 0.75);
    vignette.setColorAt(0.55, QColor(0, 0, 0, 0));
    vignette.setColorAt(1.0, QColor(0, 0, 0, 200));
    painter.fillRect(rect(), vignette);
    painter.setPen(QPen(QColor(0xD9, 0xA4, 0x41, 90), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
}

void SceneStage::paintSpotlightRoom(QPainter& painter)
{
    painter.fillRect(rect(), QColor(0x0E, 0x0B, 0x09));
    if (!backdrop.isNull()) {
        if (backdropScaled.size() != size()) {
            QPixmap cover = backdrop.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            backdropScaled = cover.copy((cover.width() - width()) / 2, (cover.height() - height()) / 2, width(), height());
        }
        painter.drawPixmap(0, 0, backdropScaled);
    }
    painter.fillRect(rect(), QColor(8, 6, 4, 150));
    QRectF box = actorBox();
    QRadialGradient spot(QPointF(box.center().x(), box.top() + box.height() * 0.35), box.width() * 0.95);
    spot.setColorAt(0.0, QColor(255, 196, 110, 70));
    spot.setColorAt(1.0, QColor(255, 196, 110, 0));
    painter.fillRect(rect(), spot);
}

void SceneStage::paintInterrogationRoom(QPainter& painter, double light)
{
    QLinearGradient wall(0, 0, 0, height());
    wall.setColorAt(0.0, QColor(0x1E, 0x15, 0x0E));
    wall.setColorAt(1.0, QColor(0x0B, 0x08, 0x06));
    painter.fillRect(rect(), wall);
    painter.setPen(QPen(QColor(0, 0, 0, 70), 2));
    for (int x = 0; x < width(); x += 90) {
        painter.drawLine(x, 0, x, static_cast<int>(height() * 0.64));
    }
    QRectF mirror(width() * 0.66, height() * 0.12, width() * 0.26, height() * 0.32);
    QLinearGradient glass(mirror.topLeft(), mirror.bottomRight());
    glass.setColorAt(0.0, QColor(40, 34, 28, 230));
    glass.setColorAt(0.45, QColor(70, 60, 48, 230));
    glass.setColorAt(0.5, QColor(30, 26, 22, 230));
    glass.setColorAt(1.0, QColor(18, 14, 11, 230));
    painter.setPen(QPen(QColor(0x3A, 0x2A, 0x1C), 6));
    painter.setBrush(glass);
    painter.drawRect(mirror);
    QRadialGradient glow(QPointF(width() / 2.0, height() * 0.3), width() * 0.45);
    glow.setColorAt(0.0, QColor(255, 190, 100, static_cast<int>(55 * light)));
    glow.setColorAt(1.0, QColor(255, 190, 100, 0));
    painter.fillRect(rect(), glow);
    if (!present) {
        QRectF seat(width() / 2.0 - height() * 0.11, height() * 0.38, height() * 0.22, height() * 0.3);
        QPainterPath back;
        back.addRoundedRect(seat, 10, 10);
        painter.setPen(QPen(QColor(0x4A, 0x34, 0x22), 2));
        painter.setBrush(QColor(0x1A, 0x12, 0x0C));
        painter.drawPath(back);
    }
}

void SceneStage::paintTable(QPainter& painter)
{
    double top = height() * 0.64;
    QPolygonF surface;
    surface << QPointF(width() * 0.18, top) << QPointF(width() * 0.82, top)
            << QPointF(width() * 0.96, height() * 0.8) << QPointF(width() * 0.04, height() * 0.8);
    QLinearGradient wood(0, top, 0, height() * 0.8);
    wood.setColorAt(0.0, QColor(0x5A, 0x3B, 0x22));
    wood.setColorAt(1.0, QColor(0x3A, 0x25, 0x15));
    painter.setPen(QPen(QColor(0x7A, 0x52, 0x30), 2));
    painter.setBrush(wood);
    painter.drawPolygon(surface);
    painter.fillRect(QRectF(width() * 0.04, height() * 0.8, width() * 0.92, height() * 0.2), QColor(0x24, 0x17, 0x0D));
    painter.save();
    painter.translate(width() * 0.36, top + (height() * 0.8 - top) * 0.5);
    painter.rotate(-6);
    painter.fillRect(QRectF(-60, -26, 120, 52), QColor(0xD8, 0xC3, 0x92));
    painter.fillRect(QRectF(-60, -26, 120, 10), QColor(0xB8, 0x9C, 0x62));
    painter.restore();
    QRectF recorder(width() * 0.6, top + (height() * 0.8 - top) * 0.3, 90, 40);
    painter.setPen(QPen(QColor(0x10, 0x0C, 0x08), 2));
    painter.setBrush(QColor(0x2A, 0x22, 0x1C));
    painter.drawRoundedRect(recorder, 4, 4);
    painter.setBrush(QColor(0x60, 0x50, 0x40));
    painter.drawEllipse(QRectF(recorder.left() + 12, recorder.top() + 10, 20, 20));
    painter.drawEllipse(QRectF(recorder.right() - 32, recorder.top() + 10, 20, 20));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0xD2, 0x45, 0x36));
    painter.drawEllipse(QRectF(recorder.center().x() - 4, recorder.top() + 6, 8, 8));
}

void SceneStage::paintLampLight(QPainter& painter, double light)
{
    double cx = width() / 2.0;
    double shadeBottom = height() * 0.16;
    painter.setPen(QPen(QColor(0x10, 0x0C, 0x08), 3));
    painter.drawLine(QPointF(cx, 0), QPointF(cx, height() * 0.08));
    QPolygonF shade;
    shade << QPointF(cx - 22, height() * 0.08) << QPointF(cx + 22, height() * 0.08)
          << QPointF(cx + 70, shadeBottom) << QPointF(cx - 70, shadeBottom);
    painter.setPen(QPen(QColor(0xD9, 0xA4, 0x41, 160), 1.5));
    painter.setBrush(QColor(0x1E, 0x18, 0x12));
    painter.drawPolygon(shade);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 230, 170, static_cast<int>(255 * light)));
    painter.drawEllipse(QPointF(cx, shadeBottom), 30, 7);
    QPolygonF cone;
    cone << QPointF(cx - 64, shadeBottom) << QPointF(cx + 64, shadeBottom)
         << QPointF(width() * 0.86, height() * 0.8) << QPointF(width() * 0.14, height() * 0.8);
    QLinearGradient beam(0, shadeBottom, 0, height() * 0.8);
    beam.setColorAt(0.0, QColor(255, 210, 140, static_cast<int>(70 * light)));
    beam.setColorAt(1.0, QColor(255, 210, 140, static_cast<int>(18 * light)));
    painter.setBrush(beam);
    painter.drawPolygon(cone);
}

QPixmap SceneStage::actorPicture(const QSize& size)
{
    QString key = actorKey + QString::number(size.width()) + "x" + QString::number(size.height());
    if (key == pictureKey) {
        return pictureCache;
    }
    pictureKey = key;
    pictureCache = QPixmap();
    QPixmap photo = Portrait::photoFor(actorKey);
    if (photo.isNull()) {
        return pictureCache;
    }
    QPixmap cover = photo.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPixmap framed(size);
    framed.fill(Qt::transparent);
    QPainter painter(&framed);
    painter.drawPixmap((size.width() - cover.width()) / 2, size.height() - cover.height(), cover);
    painter.end();
    pictureCache = framed;
    return pictureCache;
}

void SceneStage::paintSilhouette(QPainter& painter, const QRectF& box)
{
    double w = box.width();
    double cx = box.center().x();
    double headR = w * 0.16;
    double headY = box.top() + box.height() * 0.2;
    QPainterPath body;
    body.moveTo(box.left() + w * 0.06, box.bottom());
    body.cubicTo(box.left() + w * 0.06, headY + headR * 2.4, cx - headR * 2.1, headY + headR * 1.4, cx - headR * 0.55, headY + headR * 1.25);
    body.lineTo(cx + headR * 0.55, headY + headR * 1.25);
    body.cubicTo(cx + headR * 2.1, headY + headR * 1.4, box.right() - w * 0.06, headY + headR * 2.4, box.right() - w * 0.06, box.bottom());
    body.closeSubpath();
    QPainterPath head;
    head.addEllipse(QPointF(cx, headY), headR * 0.86, headR);
    QPainterPath figure = body.united(head);
    QColor rim = actorSuspect ? QColor(0xD2, 0x45, 0x36) : QColor(0xD9, 0xA4, 0x41);
    QLinearGradient fill(box.topLeft(), box.bottomLeft());
    fill.setColorAt(0.0, QColor(0x1A, 0x14, 0x10));
    fill.setColorAt(1.0, QColor(0x05, 0x04, 0x03));
    rim.setAlpha(210);
    painter.setPen(QPen(rim, 2.5));
    painter.setBrush(fill);
    painter.drawPath(figure);
    QFont mark = Kit::font(Kit::Text::Display);
    mark.setPixelSize(qMax(12, static_cast<int>(headR * 1.1)));
    painter.setFont(mark);
    rim.setAlpha(150);
    painter.setPen(rim);
    painter.drawText(QRectF(cx - headR, headY - headR, headR * 2, headR * 2), Qt::AlignCenter, "?");
}

void SceneStage::paintActor(QPainter& painter, double now)
{
    if (!present) {
        return;
    }
    QRectF box = actorBox();
    double since = now - static_cast<double>(enterAt);
    double offset = 0.0;
    double opacity = 1.0;
    double bob = 0.0;
    if (since < ENTER_MS) {
        double t = since / ENTER_MS;
        offset = (1.0 - easeOut(t)) * width() * 0.55;
        opacity = qBound(0.0, t * 2.0, 1.0);
        bob = -std::fabs(std::sin(t * PI * 4.0)) * box.height() * 0.025;
    }
    if (leaving) {
        double t = (now - static_cast<double>(leaveAt)) / LEAVE_MS;
        offset = -t * t * width() * 0.5;
        opacity = qBound(0.0, 1.0 - t, 1.0);
    }
    double breath = 1.0 + 0.012 * std::sin(now / 520.0);
    painter.save();
    painter.setOpacity(opacity);
    if (mode == Mode::Spotlight) {
        QRadialGradient shadow(QPointF(box.center().x() + offset, box.bottom() - 4), box.width() * 0.5);
        shadow.setColorAt(0.0, QColor(0, 0, 0, 160));
        shadow.setColorAt(1.0, QColor(0, 0, 0, 0));
        painter.fillRect(QRectF(box.left() + offset - 40, box.bottom() - 40, box.width() + 80, 60), shadow);
    }
    painter.translate(box.center().x() + offset, box.bottom() + bob);
    painter.scale(1.0, breath);
    painter.translate(-box.center().x(), -box.bottom());
    QPixmap picture = actorPicture(box.size().toSize());
    if (!picture.isNull()) {
        painter.drawPixmap(box.topLeft(), picture);
    } else {
        paintSilhouette(painter, box);
    }
    painter.restore();
}
