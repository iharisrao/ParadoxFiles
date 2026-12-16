#include "widgets/BstDiagram.h"

#include <QPainter>
#include <sstream>
#include <string>
#include "widgets/UiKit.h"

BstDiagram::BstDiagram(const CaseManager& caseManager, QWidget* parent)
    : QWidget(parent),
      manager(caseManager),
      count(0),
      deepest(0)
{
    setMinimumSize(360, 240);
    for (int i = 0; i < MAX_BST_NODES; ++i) {
        depths[i] = 0;
        parents[i] = -1;
    }
}

void BstDiagram::rebuild()
{
    const EvidenceBST& tree = manager.evidenceIndex();
    count = qMin(tree.count(), MAX_BST_NODES);
    deepest = 0;

    for (int i = 0; i < count; ++i) {
        std::string title;
        std::string evidenceId;
        tree.inorderAt(i, title, evidenceId);
        titles[i] = Kit::qs(title);
        ids[i] = Kit::qs(evidenceId);
        depths[i] = 0;
        parents[i] = -1;
    }

    std::ostringstream picture;
    tree.displayTree(picture);
    std::istringstream lines(picture.str());
    std::string line;
    int reverseIndex = tree.count() - 1;
    while (std::getline(lines, line) && reverseIndex >= 0) {
        std::size_t spaces = line.find_first_not_of(' ');
        if (spaces == std::string::npos) {
            continue;
        }
        if (reverseIndex < count) {
            depths[reverseIndex] = static_cast<int>(spaces / 4);
            deepest = qMax(deepest, depths[reverseIndex]);
        }
        --reverseIndex;
    }

    for (int i = 0; i < count; ++i) {
        if (depths[i] == 0) {
            continue;
        }
        int left = -1;
        for (int j = i - 1; j >= 0; --j) {
            if (depths[j] < depths[i]) {
                left = j;
                break;
            }
        }
        int right = -1;
        for (int k = i + 1; k < count; ++k) {
            if (depths[k] < depths[i]) {
                right = k;
                break;
            }
        }
        if (left >= 0 && depths[left] == depths[i] - 1) {
            parents[i] = left;
        } else if (right >= 0 && depths[right] == depths[i] - 1) {
            parents[i] = right;
        }
    }
    update();
}

void BstDiagram::setHighlight(const QString& evidenceId)
{
    highlight = evidenceId;
    update();
}

int BstDiagram::nodeCount() const
{
    return manager.evidenceIndex().count();
}

int BstDiagram::treeHeight() const
{
    return manager.evidenceIndex().height();
}

bool BstDiagram::isBalanced() const
{
    int nodes = nodeCount();
    if (nodes <= 2) {
        return true;
    }
    int smallest = 0;
    while ((2 << smallest) <= nodes) {
        ++smallest;
    }
    return treeHeight() <= smallest;
}

QRectF BstDiagram::boxFor(int index) const
{
    double margin = 16.0;
    double column = (width() - 2 * margin) / qMax(1, count);
    double boxWidth = qMin(170.0, column - 8.0);
    double boxHeight = 50.0;
    double top = 24.0;
    double gap = deepest > 0 ? qMin(110.0, (height() - top - boxHeight - 24.0) / deepest) : 0.0;
    double centreX = margin + column * (index + 0.5);
    double boxTop = top + depths[index] * gap;
    return QRectF(centreX - boxWidth / 2.0, boxTop, boxWidth, boxHeight);
}

void BstDiagram::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (count == 0) {
        painter.setFont(Kit::font(Kit::Text::BodySm));
        painter.setPen(Kit::Color::OnSurfaceVariant);
        painter.drawText(rect(), Qt::AlignCenter, "The BST is empty. Add evidence to build the index.");
        return;
    }

    QColor line = Kit::Color::Primary;
    line.setAlpha(150);
    QFont sideFont = Kit::font(Kit::Text::LabelSm);
    sideFont.setItalic(false);
    for (int i = 0; i < count; ++i) {
        if (parents[i] < 0) {
            continue;
        }
        QRectF childBox = boxFor(i);
        QRectF parentBox = boxFor(parents[i]);
        bool leftChild = parents[i] > i;
        QPointF from(parentBox.center().x() + (leftChild ? -parentBox.width() / 4 : parentBox.width() / 4), parentBox.bottom());
        QPointF to(childBox.center().x(), childBox.top());
        painter.setPen(QPen(line, 1.5));
        painter.drawLine(from, to);

        QRectF tag(from.x() - 7, from.y() + 2, 14, 14);
        QColor back = Kit::Color::Background;
        painter.setPen(QPen(Kit::Color::Primary, 1));
        painter.setBrush(back);
        painter.drawRect(tag);
        painter.setFont(sideFont);
        painter.setPen(Kit::Color::OnSurface);
        painter.drawText(tag, Qt::AlignCenter, leftChild ? "L" : "R");
    }

    QFont body = Kit::font(Kit::Text::BodySm);
    int space = static_cast<int>(boxFor(0).width()) - 16;
    for (int i = 0; i < count; ++i) {
        if (QFontMetrics(body).horizontalAdvance(titles[i]) > space) {
            body = Kit::font(Kit::Text::LabelMd);
            break;
        }
    }
    for (int i = 0; i < count; ++i) {
        QRectF box = boxFor(i);
        bool root = depths[i] == 0;
        bool chosen = !highlight.isEmpty() && ids[i] == highlight;
        QColor fill = chosen ? Kit::Color::PrimaryContainer : Kit::Color::Background;
        fill.setAlpha(chosen ? 200 : 235);
        painter.setPen(QPen(root || chosen ? Kit::Color::Primary : Kit::Color::Outline, chosen ? 2 : 1));
        painter.setBrush(fill);
        painter.drawRect(box.adjusted(0.5, 0.5, -0.5, -0.5));

        QFont small = Kit::font(Kit::Text::LabelSm);
        painter.setFont(small);
        painter.setPen(root ? Kit::Color::Primary : Kit::Color::OnSurfaceVariant);
        QString top = root ? "ROOT · " + ids[i] : ids[i];
        painter.drawText(box.adjusted(8, 4, -24, 0), Qt::AlignLeft | Qt::AlignTop, top);

        painter.setFont(Kit::iconFont(13));
        painter.setPen(Kit::Color::OnSurfaceVariant);
        painter.drawText(QRectF(box.right() - 20, box.top() + 3, 16, 16), Qt::AlignCenter, QString(QChar(Kit::Icon::PushPin)));

        int room = static_cast<int>(box.width()) - 16;
        painter.setFont(body);
        painter.setPen(chosen ? Kit::Color::PrimaryHover : Kit::Color::OnSurface);
        QString title = QFontMetrics(body).elidedText(titles[i], Qt::ElideRight, room);
        painter.drawText(box.adjusted(8, 0, -8, -6), Qt::AlignLeft | Qt::AlignBottom, title);
    }
}
