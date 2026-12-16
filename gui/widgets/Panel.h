#pragma once

#include <QFrame>

class Panel : public QFrame
{
public:
    explicit Panel(const char* look = "panel", QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};
