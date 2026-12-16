#include "widgets/BoardCanvas.h"

#include <QMouseEvent>
#include <QPainter>
#include <QRadialGradient>
#include <cmath>
#include <string>
#include "widgets/UiKit.h"

namespace
{
    const double PIN_WIDTH = 124.0;
    const double PIN_HEIGHT = 48.0;
    const double PI = 3.14159265358979;

    int splitParts(const QString& text, const QString& separator, QString* parts, int limit)
    {
        int total = 0;
        int start = 0;
        while (start <= text.size() && total < limit) {
            int end = static_cast<int>(text.indexOf(separator, start));
            if (end < 0) {
                end = static_cast<int>(text.size());
            }
            QString part = text.mid(start, end - start).trimmed();
            if (!part.isEmpty()) {
                parts[total] = part;
                ++total;
            }
            start = end + static_cast<int>(separator.size());
        }
        return total;
    }
}

BoardCanvas::BoardCanvas(const CaseManager& caseManager, QWidget* parent)
    : QWidget(parent),
      manager(caseManager),
      count(0),
      chainLength(0)
{
    setMinimumSize(420, 320);
    setCursor(Qt::PointingHandCursor);
    for (int i = 0; i < MAX_PINS; ++i) {
        isPerson[i] = false;
        degrees[i] = 0;
        visit[i] = 0;
        chain[i] = -1;
    }
}

int BoardCanvas::pinCount() const
{
    return count;
}

void BoardCanvas::rebuild()
{
    std::string caseId = manager.openCaseId();
    const ClueGraph& graph = manager.board();
    count = qMin(graph.vertexCount(caseId), MAX_PINS);
    for (int i = 0; i < count; ++i) {
        VertexInfo info;
        graph.vertexAt(caseId, i, info);
        ids[i] = Kit::qs(info.id);
        labels[i] = Kit::qs(info.label);
        isPerson[i] = info.type == "Person";
        degrees[i] = info.degree;
    }
    if (indexOf(selectedId) < 0) {
        selectedId = count > 0 ? ids[0] : QString();
    }
    if (indexOf(mostId) < 0) {
        mostId.clear();
    }
    clearMarks();
    computeLayout();
    placePins();
    update();
}

int BoardCanvas::indexOf(const QString& id) const
{
    for (int i = 0; i < count; ++i) {
        if (ids[i] == id) {
            return i;
        }
    }
    return -1;
}

int BoardCanvas::indexOfLabel(const QString& label, bool unvisitedOnly) const
{
    for (int i = 0; i < count; ++i) {
        if (labels[i] == label && (!unvisitedOnly || visit[i] == 0)) {
            return i;
        }
    }
    return -1;
}

bool BoardCanvas::linked(int a, int b) const
{
    std::string caseId = manager.openCaseId();
    return manager.board().hasEdge(caseId, Kit::ss(ids[a]), Kit::ss(ids[b]))
        || manager.board().hasEdge(caseId, Kit::ss(ids[b]), Kit::ss(ids[a]));
}

void BoardCanvas::computeLayout()
{
    if (count == 0) {
        return;
    }
    double usableX = qMax(1.0, width() - 24.0 - PIN_WIDTH);
    double usableY = qMax(1.0, height() - 68.0 - PIN_HEIGHT);

    bool edge[MAX_PINS][MAX_PINS];
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < count; ++j) {
            edge[i][j] = i != j && linked(i, j);
        }
    }

    int group[MAX_PINS];
    int groupSize[MAX_PINS];
    int groups = 0;
    for (int i = 0; i < count; ++i) {
        group[i] = -1;
    }
    for (int i = 0; i < count; ++i) {
        if (group[i] >= 0) {
            continue;
        }
        int waiting[MAX_PINS];
        int top = 0;
        waiting[top++] = i;
        group[i] = groups;
        groupSize[groups] = 0;
        while (top > 0) {
            int current = waiting[--top];
            ++groupSize[groups];
            for (int j = 0; j < count; ++j) {
                if (edge[current][j] && group[j] < 0) {
                    group[j] = groups;
                    waiting[top++] = j;
                }
            }
        }
        ++groups;
    }

    int order[MAX_PINS];
    int linkedGroups = 0;
    int loneTotal = 0;
    for (int g = 0; g < groups; ++g) {
        if (groupSize[g] > 1) {
            order[linkedGroups++] = g;
        } else {
            ++loneTotal;
        }
    }
    for (int a = 0; a < linkedGroups; ++a) {
        for (int b = a + 1; b < linkedGroups; ++b) {
            if (groupSize[order[b]] > groupSize[order[a]]) {
                int swap = order[a];
                order[a] = order[b];
                order[b] = swap;
            }
        }
    }

    int cellCount = linkedGroups + (loneTotal > 0 ? 1 : 0);
    double aspect = usableX / usableY;
    int columns = static_cast<int>(std::ceil(std::sqrt(cellCount * aspect / 2.5)));
    columns = qBound(1, columns, cellCount);
    int rows = (cellCount + columns - 1) / columns;

    double cellLeft[MAX_PINS];
    double cellRight[MAX_PINS];
    double cellTop[MAX_PINS];
    double cellBottom[MAX_PINS];
    double rowWeight[MAX_PINS];
    double rowsTotal = 0.0;
    for (int r = 0; r < rows; ++r) {
        rowWeight[r] = 2.0;
        for (int c = r * columns; c < qMin(cellCount, r * columns + columns); ++c) {
            if (c < linkedGroups) {
                rowWeight[r] = qMax(rowWeight[r], static_cast<double>(groupSize[order[c]]));
            }
        }
        rowsTotal += rowWeight[r];
    }
    double rowStart = 0.0;
    for (int r = 0; r < rows; ++r) {
        int first = r * columns;
        int last = qMin(cellCount, first + columns);
        double weightTotal = 0.0;
        for (int c = first; c < last; ++c) {
            weightTotal += c < linkedGroups ? groupSize[order[c]] : qMax(1.0, loneTotal * 0.5);
        }
        double offset = 0.0;
        for (int c = first; c < last; ++c) {
            double weight = c < linkedGroups ? groupSize[order[c]] : qMax(1.0, loneTotal * 0.5);
            cellLeft[c] = offset;
            cellRight[c] = offset + weight / weightTotal;
            offset = cellRight[c];
            cellTop[c] = rowStart;
            cellBottom[c] = rowStart + rowWeight[r] / rowsTotal;
        }
        rowStart += rowWeight[r] / rowsTotal;
    }

    for (int c = 0; c < linkedGroups; ++c) {
        int g = order[c];
        int members[MAX_PINS];
        int memberCount = 0;
        for (int i = 0; i < count; ++i) {
            if (group[i] == g) {
                members[memberCount++] = i;
            }
        }
        double px[MAX_PINS];
        double py[MAX_PINS];
        double dx[MAX_PINS];
        double dy[MAX_PINS];
        for (int m = 0; m < memberCount; ++m) {
            double angle = 2.0 * PI * m / memberCount;
            px[m] = 0.5 + 0.4 * std::cos(angle);
            py[m] = 0.5 + 0.4 * std::sin(angle);
        }
        double k = std::sqrt(1.0 / memberCount);
        double temperature = 0.1;
        for (int round = 0; round < 300; ++round) {
            for (int m = 0; m < memberCount; ++m) {
                dx[m] = 0.0;
                dy[m] = 0.0;
            }
            for (int a = 0; a < memberCount; ++a) {
                for (int b = a + 1; b < memberCount; ++b) {
                    double ox = px[a] - px[b];
                    double oy = py[a] - py[b];
                    double distance = std::sqrt(ox * ox + oy * oy) + 0.001;
                    double push = k * k / distance;
                    if (edge[members[a]][members[b]]) {
                        push -= distance * distance / k;
                    }
                    dx[a] += ox / distance * push;
                    dy[a] += oy / distance * push;
                    dx[b] -= ox / distance * push;
                    dy[b] -= oy / distance * push;
                }
            }
            for (int m = 0; m < memberCount; ++m) {
                double length = std::sqrt(dx[m] * dx[m] + dy[m] * dy[m]) + 0.0001;
                double moveBy = qMin(length, temperature);
                px[m] += dx[m] / length * moveBy;
                py[m] += dy[m] / length * moveBy;
            }
            temperature = qMax(0.002, temperature * 0.985);
        }

        double minX = px[0];
        double maxX = px[0];
        double minY = py[0];
        double maxY = py[0];
        for (int m = 1; m < memberCount; ++m) {
            minX = qMin(minX, px[m]);
            maxX = qMax(maxX, px[m]);
            minY = qMin(minY, py[m]);
            maxY = qMax(maxY, py[m]);
        }
        double cellWidth = (cellRight[c] - cellLeft[c]) * usableX;
        double cellHeight = (cellBottom[c] - cellTop[c]) * usableY;
        double scaleX = cellWidth * 0.86 / qMax(0.0001, maxX - minX);
        double scaleY = cellHeight * 0.86 / qMax(0.0001, maxY - minY);
        scaleX = qMin(scaleX, scaleY * 2.5);
        scaleY = qMin(scaleY, scaleX * 2.5);
        double centreX = (cellLeft[c] + cellRight[c]) / 2.0 * usableX;
        double centreY = (cellTop[c] + cellBottom[c]) / 2.0 * usableY;
        for (int m = 0; m < memberCount; ++m) {
            double pixelX = centreX + (px[m] - (minX + maxX) / 2.0) * scaleX;
            double pixelY = centreY + (py[m] - (minY + maxY) / 2.0) * scaleY;
            unit[members[m]] = QPointF(pixelX / usableX, pixelY / usableY);
        }
    }

    if (loneTotal > 0) {
        int c = linkedGroups;
        double cellWidth = (cellRight[c] - cellLeft[c]) * usableX;
        double cellHeight = (cellBottom[c] - cellTop[c]) * usableY;
        int loneColumns = static_cast<int>(std::ceil(std::sqrt(loneTotal * cellWidth / qMax(1.0, cellHeight) / 2.6)));
        loneColumns = qBound(1, loneColumns, loneTotal);
        int loneRows = (loneTotal + loneColumns - 1) / loneColumns;
        int placed = 0;
        for (int i = 0; i < count; ++i) {
            if (groupSize[group[i]] != 1) {
                continue;
            }
            int column = placed % loneColumns;
            int row = placed / loneColumns;
            double ux = cellLeft[c] + (cellRight[c] - cellLeft[c]) * (column + 0.5) / loneColumns;
            double uy = cellTop[c] + (cellBottom[c] - cellTop[c]) * (row + 0.5) / loneRows;
            unit[i] = QPointF(ux, uy);
            ++placed;
        }
    }
}

void BoardCanvas::placePins()
{
    double left = 12.0 + PIN_WIDTH / 2.0;
    double top = 14.0 + PIN_HEIGHT / 2.0;
    double usableX = qMax(1.0, width() - 24.0 - PIN_WIDTH);
    double usableY = qMax(1.0, height() - 68.0 - PIN_HEIGHT);
    for (int i = 0; i < count; ++i) {
        centres[i] = QPointF(left + unit[i].x() * usableX, top + unit[i].y() * usableY);
    }
    for (int round = 0; round < 200; ++round) {
        bool moved = false;
        for (int i = 0; i < count; ++i) {
            for (int j = i + 1; j < count; ++j) {
                double ox = centres[j].x() - centres[i].x();
                double oy = centres[j].y() - centres[i].y();
                double overlapX = PIN_WIDTH + 40.0 - std::fabs(ox);
                double overlapY = PIN_HEIGHT + 30.0 - std::fabs(oy);
                if (overlapX > 0 && overlapY > 0) {
                    moved = true;
                    if (overlapX / (PIN_WIDTH + 40.0) < overlapY / (PIN_HEIGHT + 30.0)) {
                        double shift = (ox >= 0 ? 1.0 : -1.0) * overlapX / 2.0;
                        centres[i].rx() -= shift;
                        centres[j].rx() += shift;
                    } else {
                        double shift = (oy >= 0 ? 1.0 : -1.0) * overlapY / 2.0;
                        centres[i].ry() -= shift;
                        centres[j].ry() += shift;
                    }
                }
            }
        }
        for (int i = 0; i < count; ++i) {
            centres[i].setX(qBound(left, centres[i].x(), left + usableX));
            centres[i].setY(qBound(top, centres[i].y(), top + usableY));
        }
        if (!moved) {
            break;
        }
    }
}

void BoardCanvas::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    computeLayout();
    placePins();
}

QRectF BoardCanvas::pinRect(int index) const
{
    return QRectF(centres[index].x() - PIN_WIDTH / 2.0, centres[index].y() - PIN_HEIGHT / 2.0, PIN_WIDTH, PIN_HEIGHT);
}

void BoardCanvas::setSelected(const QString& id)
{
    selectedId = id;
    update();
}

QString BoardCanvas::selected() const
{
    return selectedId;
}

void BoardCanvas::clearMarks()
{
    for (int i = 0; i < MAX_PINS; ++i) {
        visit[i] = 0;
        chain[i] = -1;
    }
    chainLength = 0;
    update();
}

void BoardCanvas::setVisitOrder(const QString& order)
{
    for (int i = 0; i < MAX_PINS; ++i) {
        visit[i] = 0;
    }
    QString names[MAX_PINS];
    int total = splitParts(order, ", ", names, MAX_PINS);
    for (int n = 0; n < total; ++n) {
        int index = indexOfLabel(names[n], true);
        if (index >= 0) {
            visit[index] = n + 1;
        }
    }
    update();
}

void BoardCanvas::setChain(const QString& path)
{
    chainLength = 0;
    if (path.isEmpty()) {
        update();
        return;
    }
    QString names[MAX_PINS];
    int total = splitParts(path, " -> ", names, MAX_PINS);
    int previous = -1;
    for (int n = 0; n < total; ++n) {
        int found = -1;
        for (int i = 0; i < count; ++i) {
            if (labels[i] == names[n] && (previous < 0 || linked(previous, i))) {
                found = i;
                break;
            }
        }
        if (found < 0 || chainLength >= MAX_PINS) {
            break;
        }
        chain[chainLength] = found;
        ++chainLength;
        previous = found;
    }
    update();
}

void BoardCanvas::setMostConnected(const QString& id)
{
    mostId = id;
    update();
}

bool BoardCanvas::chainEdge(int a, int b) const
{
    for (int i = 0; i + 1 < chainLength; ++i) {
        if ((chain[i] == a && chain[i + 1] == b) || (chain[i] == b && chain[i + 1] == a)) {
            return true;
        }
    }
    return false;
}

void BoardCanvas::mousePressEvent(QMouseEvent* event)
{
    for (int i = count - 1; i >= 0; --i) {
        if (pinRect(i).contains(event->position())) {
            selectedId = ids[i];
            update();
            if (onPinClicked) {
                onPinClicked(ids[i]);
            }
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void BoardCanvas::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRadialGradient beam(QPointF(width() * 0.42, height() * 0.38), qMax(width(), height()) * 0.68);
    QColor centre = Kit::Color::Primary;
    centre.setAlpha(23);
    QColor edgeColour = Kit::Color::Surface;
    edgeColour.setAlpha(225);
    beam.setColorAt(0.0, centre);
    beam.setColorAt(1.0, edgeColour);
    painter.fillRect(rect(), beam);
    painter.setPen(QPen(QColor(230, 225, 211, 4), 1));
    for (int d = -height(); d < width(); d += 6) {
        painter.drawLine(d, height(), d + height(), 0);
    }

    if (count == 0) {
        painter.setFont(Kit::font(Kit::Text::BodySm));
        painter.setPen(Kit::Color::OnSurfaceVariant);
        painter.drawText(rect(), Qt::AlignCenter, manager.hasOpenCase() ? "The board is empty." : "Open a case first.");
        return;
    }

    QFont tagFont = Kit::font(Kit::Text::LabelSm);
    tagFont.setItalic(false);
    tagFont.setPixelSize(9);
    tagFont.setWeight(QFont::Bold);
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (!linked(i, j)) {
                continue;
            }
            bool hot = chainEdge(i, j);
            QColor colour = hot ? Kit::Color::Primary : Kit::Color::Error;
            painter.setPen(QPen(colour, hot ? 2.5 : 1.5));
            painter.drawLine(centres[i], centres[j]);
            QPointF gap = centres[i] - centres[j];
            if (std::fabs(gap.x()) < PIN_WIDTH + 44.0 && std::fabs(gap.y()) < PIN_HEIGHT + 30.0) {
                continue;
            }
            QPointF middle = (centres[i] + centres[j]) / 2.0;
            QRectF tag(middle.x() - 20, middle.y() - 7, 40, 14);
            painter.setBrush(Kit::Color::Background);
            painter.setPen(QPen(colour, 1));
            painter.drawRect(tag);
            painter.setFont(tagFont);
            painter.setPen(colour);
            painter.drawText(tag, Qt::AlignCenter, "THEORY");
        }
    }

    QFont labelFont = Kit::font(Kit::Text::LabelSm);
    QFont badgeFont = Kit::font(Kit::Text::LabelSm);
    badgeFont.setItalic(false);
    for (int i = 0; i < count; ++i) {
        QRectF box = pinRect(i);
        bool chosen = ids[i] == selectedId;
        bool most = ids[i] == mostId;
        if (chosen || most) {
            QColor glow = Kit::Color::Primary;
            for (int ring = 6; ring >= 1; --ring) {
                glow.setAlpha(10);
                painter.setPen(Qt::NoPen);
                painter.setBrush(glow);
                painter.drawRoundedRect(box.adjusted(-ring * 2, -ring * 2, ring * 2, ring * 2), 4, 4);
            }
        }
        QColor fill = chosen || most ? Kit::Color::Surface : Kit::Color::Background;
        fill.setAlpha(242);
        painter.setBrush(fill);
        painter.setPen(QPen(chosen || most ? Kit::Color::Primary : Kit::Color::Outline, 1));
        painter.drawRect(box.adjusted(0.5, 0.5, -0.5, -0.5));

        QRectF iconBox(box.left() + 8, box.top() + 12, 24, 24);
        painter.setBrush(Kit::Color::SurfaceElevated);
        painter.setPen(QPen(Kit::Color::Outline, 1));
        painter.drawRect(iconBox);
        painter.setFont(Kit::iconFont(15));
        painter.setPen(isPerson[i] ? Kit::Color::Primary : Kit::Color::OnSurfaceVariant);
        painter.drawText(iconBox, Qt::AlignCenter, QString(QChar(isPerson[i] ? Kit::Icon::Person : Kit::Icon::Description)));

        painter.setFont(labelFont);
        painter.setPen(Kit::Color::OnSurface);
        QRectF textBox(box.left() + 38, box.top() + 4, box.width() - 44, box.height() - 8);
        painter.drawText(textBox, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, labels[i]);

        QRectF degreeBadge(box.right() - 10, box.top() - 10, 20, 20);
        painter.setBrush(chosen ? Kit::Color::Primary : Kit::Color::Surface);
        painter.setPen(QPen(chosen ? Kit::Color::Primary : Kit::Color::Outline, 1));
        painter.drawEllipse(degreeBadge);
        painter.setFont(badgeFont);
        painter.setPen(chosen ? Kit::Color::Background : Kit::Color::OnSurface);
        painter.drawText(degreeBadge, Qt::AlignCenter, QString::number(degrees[i]));

        if (visit[i] > 0) {
            QRectF visitBadge(box.left() - 10, box.top() - 10, 20, 20);
            painter.setBrush(Kit::Color::Primary);
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(visitBadge);
            painter.setPen(Kit::Color::Background);
            painter.drawText(visitBadge, Qt::AlignCenter, QString::number(visit[i]));
        }

        if (most) {
            QRectF banner(box.left() + 6, box.bottom() + 3, box.width() - 12, 16);
            painter.fillRect(banner, Kit::Color::Primary);
            painter.setFont(badgeFont);
            painter.setPen(Kit::Color::Background);
            painter.drawText(banner, Qt::AlignCenter, "MOST CONNECTED");
        }
    }

    QRectF legend(12, height() - 34, 220, 24);
    QColor legendFill = Kit::Color::Background;
    legendFill.setAlpha(242);
    painter.setBrush(legendFill);
    painter.setPen(QPen(Kit::Color::Outline, 1));
    painter.drawRect(legend);
    painter.setBrush(Kit::Color::Primary);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QRectF(legend.left() + 10, legend.top() + 5, 14, 14));
    painter.setFont(labelFont);
    painter.setPen(Kit::Color::OnSurface);
    painter.drawText(QRectF(legend.left() + 30, legend.top(), 110, legend.height()), Qt::AlignLeft | Qt::AlignVCenter, "visit order (BFS/DFS)");
    painter.setBrush(Kit::Color::Surface);
    painter.setPen(QPen(Kit::Color::Outline, 1));
    painter.drawEllipse(QRectF(legend.left() + 146, legend.top() + 5, 14, 14));
    painter.setPen(Kit::Color::OnSurface);
    painter.drawText(QRectF(legend.left() + 166, legend.top(), 50, legend.height()), Qt::AlignLeft | Qt::AlignVCenter, "degree");
}
