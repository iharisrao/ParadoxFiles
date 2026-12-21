#pragma once

#include <QString>
#include "widgets/BaseScreen.h"

class BrushBanner;
class Portrait;
class QGraphicsOpacityEffect;
class QLabel;
class QPushButton;
class QTimer;
class QWidget;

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
    void showPerson(int index);
    void advance();
    void typeStep();
    void placeCard();
    void animateIn();
    void finish();

    QLabel* caseTitle;
    QLabel* counter;
    QWidget* stage;
    Portrait* portrait;
    QWidget* dialogue;
    QGraphicsOpacityEffect* cardFade;
    QGraphicsOpacityEffect* dialogueFade;
    BrushBanner* nameBanner;
    QLabel* nameLabel;
    QLabel* roleLabel;
    QLabel* quoteLabel;
    QLabel* noteLabel;
    QPushButton* nextButton;
    QTimer* typer;
    QString fullQuote;
    int typed;
    int current;
    int total;
};
