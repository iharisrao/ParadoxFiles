#pragma once

#include <QString>
#include <QWidget>
#include <functional>

class QTimer;

class DialogueBox : public QWidget
{
public:
    explicit DialogueBox(QWidget* parent = nullptr);

    void say(const QString& speaker, const QString& line, const QString& note, bool danger);
    void showIdle(const QString& line);
    bool typing() const;
    void finish();

    std::function<void()> onClicked;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void typeStep();

    QTimer* typer;
    QTimer* blinker;
    QString speakerText;
    QString fullLine;
    QString noteText;
    int shown;
    bool dangerTone;
    bool blinkOn;
};
