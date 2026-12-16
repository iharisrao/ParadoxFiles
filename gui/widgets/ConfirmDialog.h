#pragma once

#include <QEventLoop>
#include <QString>
#include <QWidget>

class QLabel;

class ConfirmDialog : public QWidget
{
public:
    static bool ask(QWidget* from, const QString& title, const QString& message, const QString& confirmText);

protected:
    bool event(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    ConfirmDialog(QWidget* window, const QString& title, const QString& message, const QString& confirmText);
    void finish(bool answer);

    QWidget* holder;
    QLabel* clip;
    QEventLoop loop;
    bool accepted;
};
