#include "screens/MainMenuScreen.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRadialGradient>
#include <QVBoxLayout>
#include <cmath>
#include <functional>
#include "widgets/UiKit.h"

namespace
{
    const int EDGE_POINTS = 22;
    const double EDGE[EDGE_POINTS][2] = {
        {0, 6}, {3, 2}, {12, 5}, {24, 1}, {38, 4}, {52, 1}, {68, 5}, {82, 2}, {94, 5}, {100, 2},
        {99, 38}, {100, 72}, {98, 96}, {86, 93}, {72, 98}, {56, 94}, {41, 99}, {26, 94}, {11, 98},
        {2, 93}, {0, 97}, {1, 52}
    };
    const char* ITEM_TEXT[MENU_ITEM_COUNT] = {"NEW INVESTIGATION", "CASE ARCHIVES", "EXIT"};
}

class MenuItem : public QAbstractButton
{
public:
    MenuItem(const QString& text, bool exitItem, QWidget* parent = nullptr)
        : QAbstractButton(parent),
          caption(text),
          isExit(exitItem),
          active(false)
    {
        setText(text);
        setFixedSize(320, 50);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover);
    }

    void setActive(bool value)
    {
        active = value;
        update();
    }

    std::function<void()> onHover;

protected:
    void enterEvent(QEnterEvent* event) override
    {
        QAbstractButton::enterEvent(event);
        if (onHover) {
            onHover();
        }
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QColor textColor = isExit ? Kit::Color::OnSurfaceVariant : Kit::Color::OnSurface;
        if (active) {
            QPainterPath shape;
            for (int i = 0; i < EDGE_POINTS; ++i) {
                QPointF point(EDGE[i][0] / 100.0 * width(), EDGE[i][1] / 100.0 * height());
                if (i == 0) {
                    shape.moveTo(point);
                } else {
                    shape.lineTo(point);
                }
            }
            shape.closeSubpath();
            painter.fillPath(shape, Kit::Color::Primary);
            textColor = Kit::Color::Background;
        }
        painter.setFont(Kit::font(Kit::Text::BannerItalic));
        painter.setPen(textColor);
        painter.drawText(rect().adjusted(24, 0, -24, 0), Qt::AlignLeft | Qt::AlignVCenter, caption);
    }

private:
    QString caption;
    bool isExit;
    bool active;
};

MainMenuScreen::MainMenuScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      active(0)
{
    setBackTarget(ScreenId::MainMenu);
    setBackground(":/assets/backgrounds/bg_main_menu.jpg", 0.85);
    setFocusPolicy(Qt::StrongFocus);

    QLabel* title = Kit::label("PARADOX FILES", Kit::Text::Display);
    QFont titleFont = title->font();
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
    title->setFont(titleFont);
    QLabel* tagline = Kit::label("Every clue has a story. Every story hides the truth.", Kit::Text::BodyMd, "muted");
    QFont taglineFont = tagline->font();
    taglineFont.setItalic(true);
    tagline->setFont(taglineFont);

    QVBoxLayout* menu = new QVBoxLayout;
    menu->setSpacing(16);
    for (int i = 0; i < MENU_ITEM_COUNT; ++i) {
        items[i] = new MenuItem(ITEM_TEXT[i], i == MENU_ITEM_COUNT - 1);
        items[i]->onHover = [this, i]() { setActive(i); };
        connect(items[i], &QAbstractButton::clicked, this, [this, i]() { choose(i); });
        menu->addWidget(items[i]);
    }

    QVBoxLayout* block = new QVBoxLayout;
    block->setSpacing(16);
    block->addWidget(title);
    block->addWidget(tagline);
    block->addSpacing(16);
    block->addLayout(menu);

    QLabel* prompt = Kit::label("ENTER TO SELECT · CTRL+M SOUND ON/OFF", Kit::Text::LabelSm, "muted");
    QFont promptFont = prompt->font();
    promptFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.6);
    prompt->setFont(promptFont);
    QHBoxLayout* footer = new QHBoxLayout;
    footer->addStretch();
    footer->addWidget(prompt);

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(32, 32, 32, 24);
    page->setSpacing(16);
    page->addStretch(5);
    page->addLayout(block);
    page->addStretch(6);
    page->addWidget(Kit::divider());
    page->addLayout(footer);

    setActive(0);
}

void MainMenuScreen::refresh()
{
    setActive(0);
    BaseScreen::refresh();
}

void MainMenuScreen::goBack()
{
}

void MainMenuScreen::setActive(int index)
{
    active = index;
    for (int i = 0; i < MENU_ITEM_COUNT; ++i) {
        items[i]->setActive(i == active);
    }
}

void MainMenuScreen::choose(int index)
{
    setActive(index);
    if (index == 0) {
        startInvestigation();
    } else if (index == 1) {
        emit navigateTo(ScreenId::CaseArchives);
    } else {
        window()->close();
    }
}

void MainMenuScreen::startInvestigation()
{
    CaseRecord record;
    if (!manager.cases().current(record)) {
        emit notify("No case files found in the data folder.", Notice::Failed);
        return;
    }
    Result result = manager.openCase(record.caseId);
    if (!result.success) {
        emit notify(Kit::qs(result.message), Notice::Failed);
        return;
    }
    emit navigateTo(ScreenId::CaseIntro);
    emit notify(Kit::qs(result.message), Notice::Done);
}

void MainMenuScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Down) {
        setActive((active + 1) % MENU_ITEM_COUNT);
    } else if (event->key() == Qt::Key_Up) {
        setActive((active + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT);
    } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        choose(active);
    } else {
        BaseScreen::keyPressEvent(event);
    }
}

void MainMenuScreen::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), Kit::Color::Background);

    if (coverSize != size()) {
        QPixmap image(":/assets/backgrounds/bg_main_menu.jpg");
        cover = image.isNull() ? QPixmap() : image.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        coverSize = size();
    }
    if (!cover.isNull()) {
        painter.setOpacity(0.85);
        painter.drawPixmap((width() - cover.width()) / 2, (height() - cover.height()) / 2, cover);
        painter.setOpacity(1.0);
    }

    QLinearGradient scrim(0, 0, width(), 0);
    QColor dark = Kit::Color::Background;
    dark.setAlpha(240);
    scrim.setColorAt(0.0, dark);
    dark.setAlpha(199);
    scrim.setColorAt(0.42, dark);
    dark.setAlpha(64);
    scrim.setColorAt(1.0, dark);
    painter.fillRect(rect(), scrim);

    QPointF centre(width() * 0.86, height() * 0.88);
    double reach = std::sqrt(centre.x() * centre.x() + centre.y() * centre.y()) * 0.42;
    QRadialGradient glow(centre, reach);
    QColor teal = Kit::Color::Primary;
    teal.setAlpha(36);
    glow.setColorAt(0.0, teal);
    teal.setAlpha(0);
    glow.setColorAt(1.0, teal);
    painter.fillRect(rect(), glow);
}
