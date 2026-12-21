#pragma once

#include <QWidget>
#include "ScreenId.h"
#include "core/CaseManager.h"

class QLabel;
class QPushButton;
class CaseGauge;
class StepDots;

class CaseHeader : public QWidget
{
    Q_OBJECT

public:
    CaseHeader(CaseManager& manager, ScreenId active, QWidget* parent = nullptr);

    void refresh();

signals:
    void tabClicked(ScreenId screen);

private:
    CaseManager& manager;
    QLabel* caseLine;
    QLabel* countsLine;
    QLabel* stepLabel;
    QLabel* objectiveText;
    QPushButton* goButton;
    QPushButton* deskButton;
    StepDots* dots;
    CaseGauge* gauge;
    ScreenId activeScreen;
    ScreenId goTarget;
};
