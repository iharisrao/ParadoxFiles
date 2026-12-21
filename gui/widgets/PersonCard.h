#pragma once

#include <QAbstractButton>
#include <QString>
#include <string>
#include "models/Person.h"

class PersonCard : public QAbstractButton
{
public:
    enum class Look
    {
        Briefing,
        Suspect
    };

    PersonCard(const Person& person, Look look, QWidget* parent = nullptr);

    std::string personId() const;
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void drawTag(QPainter& painter, const QRect& line, const QString& text, const QColor& tone, bool filled);

    std::string id;
    QString portraitKey;
    QString name;
    QString role;
    bool suspect;
    Look look;
};
