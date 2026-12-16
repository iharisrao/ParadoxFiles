#pragma once

#include <QString>
#include <QWidget>

const int MAX_CHIPS = 80;

class ChipFlow : public QWidget
{
public:
    explicit ChipFlow(QWidget* parent = nullptr);

    void clear();
    void addChip(const QString& text);
    void setFromList(const QString& list, const QString& separator);
    void setNumbered(bool value);
    int chipCount() const;
    QString chipAt(int index) const;

    bool hasHeightForWidth() const override;
    int heightForWidth(int available) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int layoutChips(int available, bool draw, QPainter* painter) const;

    QString chips[MAX_CHIPS];
    int count;
    int hidden;
    bool numbered;
};
