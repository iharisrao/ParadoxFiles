#pragma once

#include <QPixmap>
#include <QPointF>
#include <QString>
#include <QWidget>
#include <functional>
#include "core/CaseManager.h"

class QPainter;

const int MAX_PINS = 60;

class BoardCanvas : public QWidget
{
public:
    explicit BoardCanvas(const CaseManager& manager, QWidget* parent = nullptr);

    void rebuild();
    void setSelected(const QString& id);
    QString selected() const;
    void setVisitOrder(const QString& order);
    void setChain(const QString& path);
    void setMostConnected(const QString& id);
    void clearMarks();
    int pinCount() const;

    std::function<void(const QString&)> onPinClicked;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void computeLayout();
    void placePins();
    int indexOf(const QString& id) const;
    int indexOfLabel(const QString& label, bool unvisitedOnly) const;
    bool linked(int a, int b) const;
    bool chainEdge(int a, int b) const;
    QRectF pinRect(int index) const;
    void buildCork();
    void drawString(QPainter& painter, int a, int b, bool hot) const;
    void drawPin(QPainter& painter, int index);

    const CaseManager& manager;
    QString ids[MAX_PINS];
    QString labels[MAX_PINS];
    bool isPerson[MAX_PINS];
    int degrees[MAX_PINS];
    int visit[MAX_PINS];
    int chain[MAX_PINS];
    QPointF unit[MAX_PINS];
    QPointF centres[MAX_PINS];
    int count;
    int chainLength;
    QString selectedId;
    QString mostId;
    QPixmap cork;
    bool suspectPin[MAX_PINS];
};
