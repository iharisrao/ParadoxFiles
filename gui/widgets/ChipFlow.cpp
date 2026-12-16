#include "widgets/ChipFlow.h"

#include <QFontMetrics>
#include <QPainter>
#include "widgets/UiKit.h"

namespace
{
    const int CHIP_HEIGHT = 22;
    const int ROW_GAP = 6;
    const int ARROW_WIDTH = 14;
}

ChipFlow::ChipFlow(QWidget* parent)
    : QWidget(parent),
      count(0),
      hidden(0),
      numbered(true)
{
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void ChipFlow::clear()
{
    count = 0;
    hidden = 0;
    updateGeometry();
    update();
}

void ChipFlow::addChip(const QString& text)
{
    if (count >= MAX_CHIPS) {
        ++hidden;
    } else {
        chips[count] = text;
        ++count;
    }
    updateGeometry();
    update();
}

void ChipFlow::setFromList(const QString& list, const QString& separator)
{
    clear();
    if (list.trimmed().isEmpty()) {
        return;
    }
    int start = 0;
    while (start <= list.size()) {
        int end = static_cast<int>(list.indexOf(separator, start));
        if (end < 0) {
            end = static_cast<int>(list.size());
        }
        QString part = list.mid(start, end - start).trimmed();
        if (!part.isEmpty()) {
            addChip(part);
        }
        start = end + static_cast<int>(separator.size());
    }
}

void ChipFlow::setNumbered(bool value)
{
    numbered = value;
    update();
}

int ChipFlow::chipCount() const
{
    return count;
}

QString ChipFlow::chipAt(int index) const
{
    if (index < 0 || index >= count) {
        return QString();
    }
    return chips[index];
}

bool ChipFlow::hasHeightForWidth() const
{
    return true;
}

int ChipFlow::heightForWidth(int available) const
{
    return layoutChips(available, false, nullptr);
}

QSize ChipFlow::sizeHint() const
{
    return QSize(300, heightForWidth(300));
}

QSize ChipFlow::minimumSizeHint() const
{
    return QSize(120, CHIP_HEIGHT);
}

int ChipFlow::layoutChips(int available, bool draw, QPainter* painter) const
{
    if (count == 0) {
        return 0;
    }

    QFont font = Kit::font(Kit::Text::LabelSm);
    QFont numberFont = font;
    numberFont.setItalic(false);
    QFontMetrics metrics(font);
    QFontMetrics numberMetrics(numberFont);

    int left = 0;
    int line = 0;
    int total = count + (hidden > 0 ? 1 : 0);
    for (int i = 0; i < total; ++i) {
        bool extra = i >= count;
        QString text = extra ? QString("+%1 more").arg(hidden) : chips[i];
        QString number = numbered && !extra ? QString::number(i + 1) : QString();
        int numberWidth = number.isEmpty() ? 0 : numberMetrics.horizontalAdvance(number) + 6;
        int chipWidth = qMin(available, numberWidth + metrics.horizontalAdvance(text) + 14);

        int needed = chipWidth + (i > 0 ? ARROW_WIDTH : 0);
        if (i > 0 && left + needed > available) {
            left = 0;
            line += CHIP_HEIGHT + ROW_GAP;
        } else if (i > 0) {
            if (draw) {
                painter->setFont(font);
                painter->setPen(Kit::Color::OnSurfaceVariant);
                painter->drawText(QRect(left, line, ARROW_WIDTH, CHIP_HEIGHT), Qt::AlignCenter, QString(QChar(0x203A)));
            }
            left += ARROW_WIDTH;
        }

        if (draw) {
            QRect box(left, line, chipWidth, CHIP_HEIGHT);
            QColor back = Kit::Color::Background;
            back.setAlpha(205);
            painter->fillRect(box, back);
            painter->setPen(Kit::Color::Outline);
            painter->drawRect(box.adjusted(0, 0, -1, -1));
            int textLeft = box.left() + 7;
            if (!number.isEmpty()) {
                painter->setFont(numberFont);
                painter->setPen(Kit::Color::Primary);
                painter->drawText(QRect(textLeft, line, numberWidth, CHIP_HEIGHT), Qt::AlignLeft | Qt::AlignVCenter, number);
                textLeft += numberWidth;
            }
            painter->setFont(font);
            painter->setPen(extra ? Kit::Color::OnSurfaceVariant : Kit::Color::OnSurface);
            QString shown = metrics.elidedText(text, Qt::ElideRight, box.right() - textLeft - 4);
            painter->drawText(QRect(textLeft, line, box.right() - textLeft, CHIP_HEIGHT), Qt::AlignLeft | Qt::AlignVCenter, shown);
        }
        left += chipWidth;
    }
    return line + CHIP_HEIGHT;
}

void ChipFlow::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::TextAntialiasing);
    layoutChips(width(), true, &painter);
}
