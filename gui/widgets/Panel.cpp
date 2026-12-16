#include "widgets/Panel.h"

#include <QPainter>

Panel::Panel(const char* look, QWidget* parent)
    : QFrame(parent)
{
    setProperty("look", look);
    setAttribute(Qt::WA_StyledBackground);
}

void Panel::paintEvent(QPaintEvent* event)
{
    QFrame::paintEvent(event);

    QPainter painter(this);
    QColor light(230, 225, 211, 6);
    QColor dark(10, 14, 18, 12);
    for (int y = 1; y < height() - 1; y += 3) {
        painter.fillRect(1, y, width() - 2, 1, light);
    }
    for (int x = 1; x < width() - 1; x += 4) {
        painter.fillRect(x, 1, 1, height() - 2, dark);
    }
}
