#pragma once

#include <QComboBox>
#include <QString>

class PickBox : public QComboBox
{
public:
    explicit PickBox(QWidget* parent = nullptr);

    void addRecord(const QString& id, const QString& name);
    QString currentId() const;
    bool selectId(const QString& id);

protected:
    void paintEvent(QPaintEvent* event) override;
};
