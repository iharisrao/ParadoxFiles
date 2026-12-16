#pragma once

#include <QFrame>
#include <QString>
#include "models/CaseRecord.h"

class QLabel;

class CaseCard : public QFrame
{
public:
    explicit CaseCard(bool large, QWidget* parent = nullptr);

    void setCase(const CaseRecord& record);
    void setEmpty(const QString& text);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void buildLarge();
    void buildSmall();

    bool large;
    QLabel* tagLabel;
    QLabel* titleLabel;
    QLabel* summaryLabel;
    QLabel* idValue;
    QLabel* difficultyValue;
    QLabel* statusValue;
    QLabel* metaLabel;
    QFrame* folderBox;
    QLabel* clip;
};
