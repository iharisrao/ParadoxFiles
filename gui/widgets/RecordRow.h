#pragma once

#include <QAbstractButton>
#include <QString>

class RecordRow : public QAbstractButton
{
public:
    enum class Tone
    {
        Teal,
        Danger,
        Muted
    };

    RecordRow(const QString& title, const QString& subtitle, QWidget* parent = nullptr);

    void setTag(const QString& text, bool danger);
    void setTag(const QString& text, Tone tone);
    void setGlyph(char16_t code);
    void setCurrent(bool current);
    bool isCurrent() const;
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString titleText;
    QString subtitleText;
    QString tagText;
    Tone tagTone;
    char16_t glyph;
    bool current;
};
