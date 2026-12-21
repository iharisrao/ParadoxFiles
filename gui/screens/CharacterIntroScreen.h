#pragma once

#include <QString>
#include "widgets/BaseScreen.h"

class QLabel;

class CharacterIntroScreen : public BaseScreen
{
public:
    explicit CharacterIntroScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    void goBack() override;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void advance();
    void typeStep();
    void placeCard();
    void animateIn();
    void finish();

    QLabel* caseTitle;
    QLabel* counter;
    int current;
    int total;
    int ticket;
    bool busy;
};
