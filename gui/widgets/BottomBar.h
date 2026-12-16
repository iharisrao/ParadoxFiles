#pragma once

#include <QString>
#include <QWidget>

class QHBoxLayout;
class QLabel;
class QPushButton;

class BottomBar : public QWidget
{
    Q_OBJECT

public:
    explicit BottomBar(bool withUndo, QWidget* parent = nullptr);

    void setLastAction(const QString& label, bool canUndo);
    void addRightWidget(QWidget* widget);

signals:
    void backClicked();
    void undoClicked();

private:
    QHBoxLayout* rightSide;
    QLabel* lastAction;
    QPushButton* undoButton;
};
