#include "widgets/UiKit.h"

#include <QApplication>
#include <QFontDatabase>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QStyle>

namespace
{
    QString barlowSemiBold = "Barlow Condensed";
    QString barlowBold = "Barlow Condensed";
    QString barlowExtraBold = "Barlow Condensed";
    QString kaushanFamily = "Kaushan Script";
    QString eliteFamily = "Special Elite";
    QString symbolsFamily = "Material Symbols Outlined";
    QString symbolsFilledFamily = "Material Symbols Paradox Filled";

    QString addFont(const QString& file, const QString& fallback)
    {
        int id = QFontDatabase::addApplicationFont(":/assets/fonts/" + file);
        if (id < 0) {
            return fallback;
        }
        QString family = QFontDatabase::applicationFontFamilies(id).value(0);
        return family.isEmpty() ? fallback : family;
    }

    QFont makeFont(const QString& family, int pixelSize, QFont::Weight weight, bool italic, qreal spacing)
    {
        QFont font(family);
        font.setPixelSize(pixelSize);
        font.setWeight(weight);
        font.setItalic(italic);
        font.setLetterSpacing(QFont::AbsoluteSpacing, spacing);
        font.setKerning(true);
        return font;
    }

    int lineHeightFor(Kit::Text style)
    {
        return style == Kit::Text::BodySm ? 22 : 26;
    }
}

void Kit::loadFonts()
{
    barlowSemiBold = addFont("BarlowCondensed-SemiBold.ttf", barlowSemiBold);
    addFont("BarlowCondensed-SemiBoldItalic.ttf", barlowSemiBold);
    barlowBold = addFont("BarlowCondensed-Bold.ttf", barlowBold);
    addFont("BarlowCondensed-BoldItalic.ttf", barlowBold);
    barlowExtraBold = addFont("BarlowCondensed-ExtraBold.ttf", barlowExtraBold);
    addFont("BarlowCondensed-ExtraBoldItalic.ttf", barlowExtraBold);
    kaushanFamily = addFont("KaushanScript-Regular.ttf", kaushanFamily);
    eliteFamily = addFont("SpecialElite-Regular.ttf", eliteFamily);
    symbolsFamily = addFont("MaterialSymbolsOutlined-Paradox.ttf", symbolsFamily);
    symbolsFilledFamily = addFont("MaterialSymbolsFilled-Paradox.ttf", symbolsFilledFamily);
}

QFont Kit::font(Text style)
{
    switch (style) {
    case Text::Display:
        return makeFont(kaushanFamily, 48, QFont::Normal, true, 1.0);
    case Text::Banner:
        return makeFont(barlowExtraBold, 22, QFont::ExtraBold, false, 2.2);
    case Text::BannerItalic:
        return makeFont(barlowExtraBold, 22, QFont::ExtraBold, true, 2.2);
    case Text::Title:
        return makeFont(barlowBold, 16, QFont::Bold, false, 1.6);
    case Text::LabelLg:
        return makeFont(barlowBold, 16, QFont::Bold, true, 1.0);
    case Text::LabelMd:
        return makeFont(barlowSemiBold, 14, QFont::DemiBold, true, 0.8);
    case Text::LabelSm:
        return makeFont(barlowSemiBold, 12, QFont::DemiBold, true, 0.8);
    case Text::Heading:
        return makeFont(barlowBold, 15, QFont::Bold, false, 1.5);
    case Text::BodySm:
        return makeFont(eliteFamily, 14, QFont::Normal, false, 0.2);
    case Text::BodyMd:
    default:
        return makeFont(eliteFamily, 16, QFont::Normal, false, 0.2);
    }
}

QFont Kit::iconFont(int pixelSize, bool filled)
{
    QFont font(filled ? symbolsFilledFamily : symbolsFamily);
    font.setPixelSize(pixelSize);
    font.setWeight(QFont::Normal);
    font.setItalic(false);
    return font;
}

QIcon Kit::glyphIcon(char16_t code, int pixelSize, const QColor& color)
{
    qreal ratio = qApp ? qApp->devicePixelRatio() : 1.0;
    QPixmap pixmap(static_cast<int>(pixelSize * ratio), static_cast<int>(pixelSize * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(iconFont(pixelSize));
    painter.setPen(color);
    painter.drawText(QRect(0, 0, pixelSize, pixelSize), Qt::AlignCenter, QString(QChar(code)));
    painter.end();

    return QIcon(pixmap);
}

QString Kit::qs(const std::string& text)
{
    return QString::fromStdString(text);
}

std::string Kit::ss(const QString& text)
{
    return text.trimmed().toStdString();
}

QString Kit::digitsOf(const std::string& id)
{
    QString digits;
    for (char letter : id) {
        if (letter >= '0' && letter <= '9') {
            digits += QChar(letter);
        }
    }
    return digits.isEmpty() ? qs(id) : digits;
}

void Kit::repolish(QWidget* widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

void Kit::setTone(QWidget* widget, const char* tone)
{
    widget->setProperty("tone", tone);
    repolish(widget);
}

QLabel* Kit::label(const QString& text, Text style, const char* tone)
{
    QLabel* result = new QLabel(text);
    result->setFont(font(style));
    result->setProperty("tone", tone);
    return result;
}

QLabel* Kit::paragraph(const QString& text, Text style, const char* tone)
{
    QLabel* result = label(QString(), style, tone);
    result->setWordWrap(true);
    result->setTextFormat(Qt::RichText);
    result->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    setParagraph(result, text, style);
    return result;
}

void Kit::setParagraph(QLabel* label, const QString& text, Text style)
{
    label->setText(QString("<div style=\"line-height:%1px;\">%2</div>")
                       .arg(lineHeightFor(style))
                       .arg(text.toHtmlEscaped()));
}

QLabel* Kit::icon(char16_t code, int pixelSize, const char* tone, bool filled)
{
    QLabel* result = new QLabel(QString(QChar(code)));
    result->setFont(iconFont(pixelSize, filled));
    result->setProperty("tone", tone);
    result->setAlignment(Qt::AlignCenter);
    result->setFixedSize(pixelSize + 2, pixelSize + 2);
    return result;
}

QLabel* Kit::paperclip(QWidget* parent)
{
    const int size = 18;
    qreal ratio = qApp ? qApp->devicePixelRatio() : 1.0;
    QPixmap pixmap(static_cast<int>(size * ratio), static_cast<int>(size * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.translate(size / 2.0, size / 2.0);
    painter.rotate(45);
    painter.translate(-size / 2.0, -size / 2.0);
    painter.setFont(iconFont(size));
    painter.setPen(Color::OnSurfaceVariant);
    painter.drawText(QRect(0, 0, size, size), Qt::AlignCenter, QString(QChar(Icon::AttachFile)));
    painter.end();

    QLabel* clip = new QLabel(parent);
    clip->setPixmap(pixmap);
    clip->setFixedSize(size, size);
    clip->setAttribute(Qt::WA_TransparentForMouseEvents);
    return clip;
}

QLabel* Kit::tag(const QString& text, const char* kind)
{
    QLabel* result = new QLabel(text);
    result->setFont(font(Text::LabelSm));
    result->setProperty("tag", kind);
    result->setAlignment(Qt::AlignCenter);
    result->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return result;
}

QPushButton* Kit::button(const QString& text, const char* kind, Text style)
{
    QPushButton* result = new QPushButton(text);
    result->setFont(font(style));
    result->setProperty("kind", kind);
    result->setCursor(Qt::PointingHandCursor);
    result->setMinimumHeight(44);
    return result;
}

QPushButton* Kit::roundButton(char16_t code)
{
    QPushButton* result = new QPushButton(QString(QChar(code)));
    result->setFont(iconFont(18));
    result->setProperty("kind", "round");
    result->setCursor(Qt::PointingHandCursor);
    result->setFixedSize(44, 44);
    return result;
}

QLineEdit* Kit::searchField(const QString& placeholder)
{
    QLineEdit* result = new QLineEdit;
    result->setFont(font(Text::LabelMd));
    result->setPlaceholderText(placeholder);
    result->setProperty("field", "search");
    result->addAction(glyphIcon(Icon::Search, 18, Color::OnSurfaceVariant), QLineEdit::LeadingPosition);
    result->setMinimumHeight(38);
    result->setClearButtonEnabled(false);
    return result;
}

QLineEdit* Kit::formField(const QString& placeholder)
{
    QLineEdit* result = new QLineEdit;
    result->setFont(font(Text::BodyMd));
    result->setPlaceholderText(placeholder);
    result->setProperty("field", "form");
    result->setMinimumHeight(34);
    return result;
}

QFrame* Kit::divider(bool vertical)
{
    QFrame* line = new QFrame;
    line->setProperty("line", true);
    line->setFrameShape(QFrame::NoFrame);
    if (vertical) {
        line->setFixedWidth(1);
    } else {
        line->setFixedHeight(1);
    }
    return line;
}
