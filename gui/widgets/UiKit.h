#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QString>
#include <string>

class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

namespace Kit
{
    enum class Text
    {
        Display,
        Banner,
        BannerItalic,
        Title,
        LabelLg,
        LabelMd,
        LabelSm,
        Heading,
        BodyMd,
        BodySm
    };

    namespace Color
    {
        inline const QColor Background(0x0E, 0x0B, 0x09);
        inline const QColor Surface(0x1A, 0x14, 0x10);
        inline const QColor SurfaceElevated(0x24, 0x1C, 0x16);
        inline const QColor Outline(0x4A, 0x3A, 0x2C);
        inline const QColor Primary(0xD9, 0xA4, 0x41);
        inline const QColor PrimaryHover(0xF5, 0xCE, 0x7A);
        inline const QColor PrimaryContainer(0x3D, 0x2A, 0x0C);
        inline const QColor OnSurface(0xF0, 0xE6, 0xD2);
        inline const QColor OnSurfaceVariant(0xA8, 0x98, 0x82);
        inline const QColor Error(0xD2, 0x45, 0x36);
        inline const QColor Disabled(0x4E, 0x42, 0x38);
    }

    namespace Icon
    {
        const char16_t Search = 0xEF7A;
        const char16_t Person = 0xF0D3;
        const char16_t Group = 0xEA21;
        const char16_t Inventory = 0xE1A1;
        const char16_t FolderOpen = 0xE2C8;
        const char16_t Hub = 0xE9F4;
        const char16_t Undo = 0xE166;
        const char16_t Check = 0xE668;
        const char16_t Description = 0xE873;
        const char16_t ArrowBack = 0xE5C4;
        const char16_t AttachFile = 0xE226;
        const char16_t Warning = 0xF083;
        const char16_t Error = 0xF8B6;
        const char16_t NewFolder = 0xE2CC;
        const char16_t AccountTree = 0xE97A;
        const char16_t VoiceOver = 0xE91F;
        const char16_t MeetingRoom = 0xEB4F;
        const char16_t PlayArrow = 0xE037;
        const char16_t Tape = 0xE0D9;
        const char16_t Fingerprint = 0xE90D;
        const char16_t Videocam = 0xE04B;
        const char16_t Label = 0xE893;
        const char16_t ExpandMore = 0xE5CF;
        const char16_t ChevronRight = 0xE5CC;
        const char16_t PushPin = 0xF10D;
        const char16_t ArrowForward = 0xE5C8;
        const char16_t Mic = 0xE31D;
        const char16_t Close = 0xE5CD;
    }

    void loadFonts();
    QFont font(Text style);
    QFont iconFont(int pixelSize, bool filled = false);
    QIcon glyphIcon(char16_t code, int pixelSize, const QColor& color);

    QString qs(const std::string& text);
    std::string ss(const QString& text);
    QString digitsOf(const std::string& id);

    void repolish(QWidget* widget);
    void setTone(QWidget* widget, const char* tone);
    QLabel* label(const QString& text, Text style, const char* tone = "");
    QLabel* paragraph(const QString& text, Text style, const char* tone = "");
    void setParagraph(QLabel* label, const QString& text, Text style);
    QLabel* icon(char16_t code, int pixelSize, const char* tone = "", bool filled = false);
    QLabel* paperclip(QWidget* parent);
    QLabel* tag(const QString& text, const char* kind);
    QPushButton* button(const QString& text, const char* kind, Text style = Text::LabelMd);
    QPushButton* roundButton(char16_t code);
    QLineEdit* searchField(const QString& placeholder);
    QLineEdit* formField(const QString& placeholder);
    QFrame* divider(bool vertical = false);
}
