#pragma once

#include <QElapsedTimer>
#include <QPixmap>
#include <QString>
#include <QWidget>
#include <functional>

class QPainter;
class QTimer;

class SceneStage : public QWidget
{
public:
    enum class Mode
    {
        Spotlight,
        Interrogation
    };

    explicit SceneStage(Mode mode, QWidget* parent = nullptr);

    void setBackdrop(const QString& path);
    void setOverlay(QWidget* widget, int overlayHeight);
    void enter(const QString& key, bool suspect);
    void leave(const std::function<void()>& done);
    void clearActor();
    bool hasActor() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void tick();
    QRectF actorBox() const;
    void paintSpotlightRoom(QPainter& painter);
    void paintInterrogationRoom(QPainter& painter, double light);
    void paintTable(QPainter& painter);
    void paintLampLight(QPainter& painter, double light);
    void paintActor(QPainter& painter, double now);
    QPixmap actorPicture(const QSize& size);
    void paintSilhouette(QPainter& painter, const QRectF& box);

    Mode mode;
    QPixmap backdrop;
    QPixmap backdropScaled;
    QPixmap pictureCache;
    QString pictureKey;
    QWidget* overlay;
    int overlayHeight;
    QTimer* ticker;
    QElapsedTimer clock;
    QString actorKey;
    bool actorSuspect;
    bool present;
    bool leaving;
    qint64 enterAt;
    qint64 leaveAt;
    std::function<void()> afterLeave;
};
