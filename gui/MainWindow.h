#pragma once

#include <QString>
#include <QWidget>
#include "ScreenId.h"
#include "core/CaseManager.h"
#include "widgets/BaseScreen.h"

class QFrame;
class QLabel;
class QStackedWidget;
class QTimer;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void showScreen(ScreenId screen);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void addScreen(ScreenId id, BaseScreen* screen);
    BaseScreen* placeholder(const QString& title, ScreenId back);
    BaseScreen* current() const;
    void showNotice(const QString& text, BaseScreen::Notice kind);
    void placeNotice();

    CaseManager manager;
    QStackedWidget* stack;
    BaseScreen* screens[SCREEN_COUNT];
    ScreenId currentId;
    QFrame* notice;
    QLabel* noticeIcon;
    QLabel* noticeText;
    QTimer* noticeTimer;
};