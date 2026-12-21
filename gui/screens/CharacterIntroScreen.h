#pragma once

#include "widgets/BaseScreen.h"

class DialogueBox;
class QLabel;
class SceneStage;

class CharacterIntroScreen : public BaseScreen
{
public:
    explicit CharacterIntroScreen(CaseManager& manager, QWidget* parent = nullptr);

    void refresh() override;
    void goBack() override;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void bringIn(int index);
    void speak();
    void advance();
    void finish();

    QLabel* caseTitle;
    QLabel* counter;
    SceneStage* stage;
    DialogueBox* dialogue;
    int current;
    int total;
    int ticket;
    bool busy;
};
