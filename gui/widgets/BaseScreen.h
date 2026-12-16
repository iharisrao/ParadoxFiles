#pragma once

#include <QString>
#include <QWidget>
#include "ScreenId.h"
#include "core/CaseManager.h"

class BaseScreen : public QWidget
{
    Q_OBJECT

public:
    enum class Notice
    {
        Done,
        Undone,
        Failed
    };

    explicit BaseScreen(CaseManager& manager, QWidget* parent = nullptr);

    virtual void refresh();
    virtual void goBack();
    virtual bool showsUndo() const;
    void performUndo();
    ScreenId backTarget() const;
    void setBackTarget(ScreenId screen);

signals:
    void navigateTo(ScreenId screen);
    void notify(const QString& text, BaseScreen::Notice kind);

protected:
    void setBackground(const QString& path, double opacity);
    QString recordName(const QString& id) const;
    bool currentCase(CaseRecord& record) const;
    virtual void undoFinished(const QString& label, const Result& result);
    void paintEvent(QPaintEvent* event) override;

    CaseManager& manager;

private:
    ScreenId back;
    QString backgroundPath;
    double backgroundOpacity;
};
