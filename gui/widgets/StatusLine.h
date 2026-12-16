#pragma once

#include <QFrame>
#include <QString>

class QLabel;

class StatusLine : public QFrame
{
public:
    explicit StatusLine(bool boxed = false, QWidget* parent = nullptr);

    void showDone(const QString& text);
    void showError(const QString& text);
    void showResult(bool success, const QString& text);
    QString text() const;

private:
    QLabel* iconLabel;
    QLabel* textLabel;
};
