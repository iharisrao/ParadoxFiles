#pragma once

#include <QString>
#include "widgets/BaseScreen.h"

class CaseStamp;
class QLabel;

class ResultScreen : public BaseScreen
{
public:
    explicit ResultScreen(CaseManager& manager, QWidget* parent = nullptr);

    void showResult(bool correct, const QString& caseLine, const QString& explanation);

private:
    QLabel* caseLabel;
    CaseStamp* stamp;
    QLabel* mismatch;
    QLabel* explanationText;
};
