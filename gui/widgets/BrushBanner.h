#pragma once

#include <QString>
#include <QWidget>

class BrushBanner : public QWidget
{
public:
    explicit BrushBanner(const QString& text = QString(), QWidget* parent = nullptr);

    void setText(const QString& text);
    void setSideText(const QString& text);
    void setCompact(bool value);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString mainText;
    QString sideText;
    bool compact;
};
