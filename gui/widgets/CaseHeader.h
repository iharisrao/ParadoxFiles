#pragma once

#include <QWidget>
#include "ScreenId.h"
#include "core/CaseManager.h"

class QLabel;
class HeaderTab;
class CaseGauge;

const int HEADER_TAB_COUNT = 6;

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
    HeaderTab* tabs[HEADER_TAB_COUNT];
    CaseGauge* gauge;
};
