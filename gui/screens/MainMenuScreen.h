#pragma once

#include <QPixmap>
#include <QSize>
#include "widgets/BaseScreen.h"

class MenuItem;

const int MENU_ITEM_COUNT = 3;

class MainMenuScreen : public BaseScreen
{
public:
    explicit MainMenuScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    void goBack() override;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void setActive(int index);
    void choose(int index);
    void startInvestigation();

    MenuItem* items[MENU_ITEM_COUNT];
    int active;
    QPixmap cover;
    QSize coverSize;
};
