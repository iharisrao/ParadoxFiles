#include "widgets/BaseScreen.h"

#include <QPainter>
#include <QPixmap>
#include <QRadialGradient>
#include <cmath>
#include "widgets/UiKit.h"

namespace
{
    struct BackdropCache
    {
        QString path;
        QSize size;
        QPixmap pixmap;
    };

    BackdropCache& backdropCache()
    {
        static BackdropCache cache;
        return cache;
    }

    const QPixmap& coverPixmap(const QString& path, const QSize& size)
    {
        BackdropCache& cache = backdropCache();
        if (path != cache.path || size != cache.size) {
            QPixmap source(path);
            cache.path = path;
            cache.size = size;
            if (source.isNull()) {
                cache.pixmap = QPixmap();
            }
            else {
                cache.pixmap = source.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            }
        }
        return cache.pixmap;
    }
}

BaseScreen::BaseScreen(CaseManager& caseManager, QWidget* parent)
    : QWidget(parent),
    manager(caseManager),
    back(ScreenId::MainMenu),
    backgroundPath(":/assets/backgrounds/bg_office.jpg"),
    backgroundOpacity(0.40)
{
}

void BaseScreen::refresh()
{
    update();
}

void BaseScreen::goBack()
{
    emit navigateTo(back);
}

bool BaseScreen::showsUndo() const
{
    return false;
}

void BaseScreen::performUndo()
{
    QString label = Kit::qs(manager.lastActionLabel());
    Result result = manager.undo();

    if (result.success) {
        QString text = "Undone: " + label;
        if (label.count(' ') == 1) {
            QString name = recordName(label.section(' ', 1));
            if (!name.isEmpty()) {
                text += " " + name;
            }
        }
        refresh();
        emit notify(text + ".", Notice::Undone);
    }
    else {
        emit notify(Kit::qs(result.message), Notice::Failed);
    }

    undoFinished(label, result);
}

ScreenId BaseScreen::backTarget() const
{
    return back;
}

void BaseScreen::setBackTarget(ScreenId screen)
{
    back = screen;
}

void BaseScreen::setBackground(const QString& path, double opacity)
{
    backgroundPath = path;
    backgroundOpacity = opacity;
    update();
}

QString BaseScreen::recordName(const QString& id) const
{
    std::string caseId = manager.openCaseId();
    Person person;
    if (manager.people().searchPerson(caseId, Kit::ss(id), person)) {
        return Kit::qs(person.name);
    }
    Evidence item;
    if (manager.evidence().searchEvidence(caseId, Kit::ss(id), item)) {
        return Kit::qs(item.title);
    }
    return QString();
}

bool BaseScreen::currentCase(CaseRecord& record) const
{
    if (!manager.hasOpenCase()) {
        return false;
    }
    return manager.cases().searchCase(manager.openCaseId(), record);
}

void BaseScreen::undoFinished(const QString&, const Result&)
{
}

void BaseScreen::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), Kit::Color::Background);

    QPixmap image = coverPixmap(backgroundPath, size());
    if (!image.isNull()) {
        int x = (width() - image.width()) / 2;
        int y = (height() - image.height()) / 2;
        painter.setOpacity(backgroundOpacity);
        painter.drawPixmap(x, y, image);
        painter.setOpacity(1.0);
    }

    painter.save();
    painter.translate(width() / 2.0, height() / 2.0);
    painter.scale(width() / 2.0 * std::sqrt(2.0), height() / 2.0 * std::sqrt(2.0));
    QRadialGradient vignette(QPointF(0, 0), 1.0);
    QColor edge = Kit::Color::Background;
    edge.setAlpha(64);
    vignette.setColorAt(0.0, edge);
    vignette.setColorAt(0.35, edge);
    edge.setAlpha(235);
    vignette.setColorAt(1.0, edge);
    painter.fillRect(QRectF(-1, -1, 2, 2), vignette);
    painter.restore();

    QPointF glowCentre(width() * 0.86, height() * 0.88);
    double reach = std::sqrt(glowCentre.x() * glowCentre.x() + glowCentre.y() * glowCentre.y()) * 0.42;
    QRadialGradient glow(glowCentre, reach);
    QColor teal = Kit::Color::Primary;
    teal.setAlpha(36);
    glow.setColorAt(0.0, teal);
    teal.setAlpha(0);
    glow.setColorAt(1.0, teal);
    painter.fillRect(rect(), glow);
}