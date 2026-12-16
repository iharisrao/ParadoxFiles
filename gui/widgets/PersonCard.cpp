#include "widgets/PersonCard.h"

#include <QPainter>
#include "widgets/UiKit.h"

namespace
{
    const int CLIP_ROOM = 6;
}

PersonCard::PersonCard(const Person& person, Look cardLook, QWidget* parent)
    : QAbstractButton(parent),
    id(person.personId),
    name(Kit::qs(person.name)),
    role(Kit::qs(person.role).toUpper()),
    suspect(person.type == "Suspect"),
    look(cardLook)
{
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::NoFocus);
    if (look == Look::Suspect) {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(274, 268 + CLIP_ROOM);
    }
    else {
        setFixedSize(213, 173 + CLIP_ROOM);
    }
}

std::string PersonCard::personId() const
{
    return id;
}

QSize PersonCard::sizeHint() const
{
    return size();
}

void PersonCard::drawTag(QPainter& painter, const QRect& line, const QString& text, const QColor& tone, bool filled)
{
    QFont font = Kit::font(Kit::Text::LabelSm);
    int tagWidth = QFontMetrics(font).horizontalAdvance(text) + 18;
    QRect box(line.center().x() - tagWidth / 2, line.top(), tagWidth, 20);
    if (filled) {
        painter.fillRect(box, tone);
        painter.setPen(Kit::Color::Background);
    }
    else {
        QColor back = Kit::Color::Background;
        back.setAlpha(153);
        painter.fillRect(box, back);
        QColor border = tone;
        border.setAlpha(217);
        painter.setPen(border);
        painter.drawRect(box.adjusted(0, 0, -1, -1));
        painter.setPen(tone);
    }
    painter.setFont(font);
    painter.drawText(box, Qt::AlignCenter, text);
}

void PersonCard::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    bool big = look == Look::Suspect;
    bool chosen = big && isChecked();
    bool hovered = big && underMouse() && !chosen;
    QRectF card(0.5, CLIP_ROOM + 0.5, width() - 1.0, height() - CLIP_ROOM - 1.0);

    if (chosen) {
        for (int ring = 1; ring <= 6; ++ring) {
            QColor glow = Kit::Color::Primary;
            glow.setAlpha(3 * (7 - ring));
            painter.setPen(QPen(glow, 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(card.adjusted(-ring + 2, -ring + 2, ring - 2, ring - 2));
        }
    }

    QColor fill = Kit::Color::Background;
    fill.setAlpha(230);
    QColor border = Kit::Color::Outline;
    if (chosen) {
        border = Kit::Color::Primary;
    }
    else if (hovered) {
        border = Kit::Color::Primary;
        border.setAlpha(140);
    }
    painter.setBrush(fill);
    painter.setPen(QPen(border, chosen ? 1.5 : 1.0));
    painter.drawRect(card);

    int avatarSize = big ? 86 * 4 / 3 : 66;
    int avatarTop = CLIP_ROOM + (big ? 24 : 16);
    QRect avatar((width() - avatarSize) / 2, avatarTop, avatarSize, avatarSize);
    painter.setPen(QPen(Kit::Color::Outline, 1));
    painter.setBrush(QColor(0x1B, 0x26, 0x2E));
    painter.drawRect(QRectF(avatar).adjusted(0.5, 0.5, -0.5, -0.5));

    QColor iconColor = Kit::Color::OnSurfaceVariant;
    if (chosen || (!big && !suspect)) {
        iconColor = Kit::Color::Primary;
    }
    painter.setFont(Kit::iconFont(big ? 90 : 46, true));
    painter.setPen(iconColor);
    painter.drawText(avatar, Qt::AlignCenter, QString(QChar(Kit::Icon::Person)));

    int y = avatar.bottom() + (big ? 22 : 12);
    QFont nameFont = Kit::font(big ? Kit::Text::LabelLg : Kit::Text::LabelMd);
    nameFont.setWeight(QFont::Bold);
    painter.setFont(nameFont);
    painter.setPen(chosen ? Kit::Color::Primary : Kit::Color::OnSurface);
    QString shownName = QFontMetrics(nameFont).elidedText(name, Qt::ElideRight, width() - 20);
    painter.drawText(QRect(10, y, width() - 20, 20), Qt::AlignHCenter | Qt::AlignVCenter, shownName);

    y += big ? 24 : 18;
    QFont roleFont = Kit::font(Kit::Text::LabelSm);
    painter.setFont(roleFont);
    painter.setPen(Kit::Color::OnSurfaceVariant);
    QString shownRole = QFontMetrics(roleFont).elidedText(role, Qt::ElideRight, width() - 20);
    painter.drawText(QRect(10, y, width() - 20, 16), Qt::AlignHCenter | Qt::AlignVCenter, shownRole);

    y += big ? 36 : 22;
    QRect tagLine(0, y, width(), 20);
    if (big) {
        if (chosen) {
            drawTag(painter, tagLine, "SELECTED", Kit::Color::Primary, true);
        }
        else {
            drawTag(painter, tagLine, "SUSPECT", Kit::Color::OnSurfaceVariant, false);
        }
    }
    else if (suspect) {
        drawTag(painter, tagLine, "SUSPECT", Kit::Color::Error, false);
    }
    else {
        drawTag(painter, tagLine, "WITNESS", Kit::Color::Primary, false);
    }

    painter.save();
    painter.translate(width() - 20, 9);
    painter.rotate(45);
    painter.setFont(Kit::iconFont(17));
    painter.setPen(Kit::Color::OnSurfaceVariant);
    painter.drawText(QRect(-9, -9, 18, 18), Qt::AlignCenter, QString(QChar(Kit::Icon::AttachFile)));
    painter.restore();
}
