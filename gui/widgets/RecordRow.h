#pragma once

#include <QAbstractButton>
#include <QString>

class RecordRow : public QAbstractButton
{
public:
    RecordRow(const QString& title, const QString& subtitle, QWidget* parent = nullptr);

    void setTag(const QString& text, bool danger);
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
    bool tagDanger;
    char16_t glyph;
    bool current;
};