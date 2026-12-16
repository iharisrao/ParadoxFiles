#include "widgets/RecordRow.h"

#include <QPainter>
#include "widgets/UiKit.h"

RecordRow::RecordRow(const QString& title, const QString& subtitle, QWidget* parent)
    : QAbstractButton(parent),
      titleText(title),
      subtitleText(subtitle),
      tagTone(Tone::Teal),
      glyph(0),
      current(false)
{
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFocusPolicy(Qt::NoFocus);
}

void RecordRow::setTag(const QString& text, bool danger)
{
    setTag(text, danger ? Tone::Danger : Tone::Teal);
}

void RecordRow::setTag(const QString& text, Tone tone)
{
    tagText = text;
    tagTone = tone;
    update();
}

void RecordRow::setGlyph(char16_t code)
{
    glyph = code;
    update();
}

void RecordRow::setCurrent(bool value)
{
    current = value;
    update();
}

bool RecordRow::isCurrent() const
{
    return current;
}

QSize RecordRow::sizeHint() const
{
    return QSize(240, subtitleText.isEmpty() ? 46 : 58);
}

void RecordRow::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    QRect area = rect();
    bool hovered = underMouse();

    QColor teal = Kit::Color::Primary;
    if (current) {
        QColor fill = Kit::Color::PrimaryContainer;
        fill.setAlpha(102);
        painter.fillRect(area, fill);
        QColor edge = teal;
        edge.setAlpha(166);
        painter.setPen(edge);
        painter.drawRect(area.adjusted(0, 0, -1, -1));
        painter.fillRect(0, 0, 3, height(), teal);
        painter.fillRect(0, 0, 10, 2, teal);
        painter.fillRect(0, height() - 2, 10, 2, teal);
        painter.fillRect(width() - 3, 0, 3, height(), teal);
        painter.fillRect(width() - 10, 0, 10, 2, teal);
        painter.fillRect(width() - 10, height() - 2, 10, 2, teal);
    } else {
        QColor fill = hovered ? Kit::Color::SurfaceElevated : Kit::Color::Background;
        if (!hovered) {
            fill.setAlpha(153);
        }
        painter.fillRect(area, fill);
        QColor line = teal;
        line.setAlpha(hovered ? 255 : 102);
        painter.fillRect(0, height() - 1, width(), 1, line);
    }

    int right = width() - 16;
    if (!tagText.isEmpty()) {
        QFont tagFont = Kit::font(Kit::Text::LabelSm);
        int tagWidth = QFontMetrics(tagFont).horizontalAdvance(tagText) + 18;
        QRect tagBox(right - tagWidth, (height() - 20) / 2, tagWidth, 20);
        QColor tone = Kit::Color::Primary;
        if (tagTone == Tone::Danger) {
            tone = Kit::Color::Error;
        } else if (tagTone == Tone::Muted) {
            tone = Kit::Color::OnSurfaceVariant;
        }
        QColor back = Kit::Color::Background;
        back.setAlpha(153);
        painter.fillRect(tagBox, back);
        QColor border = tagTone == Tone::Muted ? Kit::Color::Disabled : tone;
        border.setAlpha(217);
        painter.setPen(border);
        painter.drawRect(tagBox.adjusted(0, 0, -1, -1));
        painter.setPen(tone);
        painter.setFont(tagFont);
        painter.drawText(tagBox, Qt::AlignCenter, tagText);
        right = tagBox.left() - 12;
    } else if (glyph != 0) {
        QRect iconBox(right - 20, (height() - 20) / 2, 20, 20);
        painter.setFont(Kit::iconFont(18));
        painter.setPen(current ? teal : Kit::Color::OnSurfaceVariant);
        painter.drawText(iconBox, Qt::AlignCenter, QString(QChar(glyph)));
        right = iconBox.left() - 12;
    }

    QFont titleFont = Kit::font(Kit::Text::LabelLg);
    painter.setFont(titleFont);
    painter.setPen(current ? teal : Kit::Color::OnSurface);
    int textWidth = right - 16;
    QString title = QFontMetrics(titleFont).elidedText(titleText, Qt::ElideRight, textWidth);

    if (subtitleText.isEmpty()) {
        painter.drawText(QRect(16, 0, textWidth, height()), Qt::AlignLeft | Qt::AlignVCenter, title);
        return;
    }

    painter.drawText(QRect(16, 10, textWidth, 22), Qt::AlignLeft | Qt::AlignVCenter, title);
    QFont subFont = Kit::font(Kit::Text::LabelSm);
    painter.setFont(subFont);
    painter.setPen(current ? QColor(teal.red(), teal.green(), teal.blue(), 200) : Kit::Color::OnSurfaceVariant);
    QString subtitle = QFontMetrics(subFont).elidedText(subtitleText, Qt::ElideRight, textWidth);
    painter.drawText(QRect(16, 32, textWidth, 16), Qt::AlignLeft | Qt::AlignVCenter, subtitle);
}
