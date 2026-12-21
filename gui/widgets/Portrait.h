#pragma once

#include <QPixmap>
#include <QRect>
#include <QString>
#include <QWidget>

class QPainter;

class Portrait : public QWidget
{
public:
    explicit Portrait(QWidget* parent = nullptr);

    void setPerson(const QString& personId, const QString& name, bool suspect);

    static QPixmap photoFor(const QString& personId);
    static void paint(QPainter& painter, const QRect& area, const QString& personId, bool suspect);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString id;
    QString caption;
    bool isSuspect;
};
