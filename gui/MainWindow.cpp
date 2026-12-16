#include "MainWindow.h"

#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>
#include "screens/CaseArchivesScreen.h"
#include "screens/CaseIntroScreen.h"
#include "screens/ConclusionScreen.h"
#include "screens/PeopleScreen.h"
#include "screens/ResultScreen.h"
#include "widgets/UiKit.h"

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent),
    currentId(ScreenId::MainMenu)
{
    setWindowTitle("PARADOX FILES");
    setMinimumSize(1100, 660);

    for (int i = 0; i < SCREEN_COUNT; ++i) {
        screens[i] = nullptr;
    }

    stack = new QStackedWidget;
    QScrollArea* scroller = new QScrollArea;
    scroller->setWidgetResizable(true);
    scroller->setFrameShape(QFrame::NoFrame);
    scroller->setWidget(stack);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(scroller);

    ConclusionScreen* conclusion = new ConclusionScreen(manager);
    ResultScreen* result = new ResultScreen(manager);
    connect(conclusion, &ConclusionScreen::concluded, result, &ResultScreen::showResult);

    addScreen(ScreenId::MainMenu, placeholder("MAIN MENU", ScreenId::CaseArchives));
    addScreen(ScreenId::CaseArchives, new CaseArchivesScreen(manager));
    addScreen(ScreenId::CaseIntro, new CaseIntroScreen(manager));
    addScreen(ScreenId::InvestigationRoom, placeholder("INVESTIGATION ROOM", ScreenId::CaseIntro));
    addScreen(ScreenId::People, new PeopleScreen(manager));
    addScreen(ScreenId::Evidence, placeholder("EVIDENCE", ScreenId::InvestigationRoom));
    addScreen(ScreenId::Interviews, placeholder("INTERVIEWS", ScreenId::InvestigationRoom));
    addScreen(ScreenId::CaseFileTree, placeholder("CASE FILE TREE", ScreenId::InvestigationRoom));
    addScreen(ScreenId::Board, placeholder("BOARD", ScreenId::InvestigationRoom));
    addScreen(ScreenId::Conclusion, conclusion);
    addScreen(ScreenId::Result, result);

    notice = new QFrame(this);
    notice->setProperty("look", "notice");
    notice->setAttribute(Qt::WA_StyledBackground);
    noticeIcon = Kit::icon(Kit::Icon::Check, 16, "teal");
    noticeText = Kit::label(QString(), Kit::Text::LabelMd);
    QHBoxLayout* noticeRow = new QHBoxLayout(notice);
    noticeRow->setContentsMargins(14, 8, 16, 8);
    noticeRow->setSpacing(8);
    noticeRow->addWidget(noticeIcon);
    noticeRow->addWidget(noticeText);
    notice->hide();

    noticeTimer = new QTimer(this);
    noticeTimer->setSingleShot(true);
    noticeTimer->setInterval(3500);
    connect(noticeTimer, &QTimer::timeout, notice, &QWidget::hide);

    QShortcut* escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escape, &QShortcut::activated, this, [this]() { current()->goBack(); });
    QShortcut* undo = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z), this);
    connect(undo, &QShortcut::activated, this, [this]() {
        if (current()->showsUndo()) {
            current()->performUndo();
        }
        });

    QString folder = QCoreApplication::applicationDirPath() + "/data";
    LoadReport report = manager.loadData(Kit::ss(folder));
    showScreen(ScreenId::MainMenu);
    if (report.loaded == 0) {
        showNotice("No case files found in the data folder.", BaseScreen::Notice::Failed);
    }
    else if (report.skipped > 0) {
        showNotice(QString("Loaded %1 records, skipped %2.").arg(report.loaded).arg(report.skipped),
            BaseScreen::Notice::Failed);
    }
}

void MainWindow::addScreen(ScreenId id, BaseScreen* screen)
{
    screens[static_cast<int>(id)] = screen;
    stack->addWidget(screen);
    connect(screen, &BaseScreen::navigateTo, this, &MainWindow::showScreen);
    connect(screen, &BaseScreen::notify, this, &MainWindow::showNotice);
}

BaseScreen* MainWindow::placeholder(const QString& title, ScreenId back)
{
    BaseScreen* screen = new BaseScreen(manager);
    screen->setBackTarget(back);

    QLabel* heading = Kit::label(title, Kit::Text::Display);
    QLabel* note = Kit::label("THIS SCREEN IS NOT BUILT YET", Kit::Text::Title, "muted");
    QPushButton* archives = Kit::button("CASE ARCHIVES", "primary");
    QPushButton* people = Kit::button("PEOPLE RECORDS", "secondary");
    QPushButton* conclusion = Kit::button("SUBMIT CONCLUSION", "secondary");
    connect(archives, &QPushButton::clicked, this, [this]() { showScreen(ScreenId::CaseArchives); });
    connect(people, &QPushButton::clicked, this, [this]() { showScreen(ScreenId::People); });
    connect(conclusion, &QPushButton::clicked, this, [this]() { showScreen(ScreenId::Conclusion); });

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addWidget(archives);
    buttons->addWidget(people);
    buttons->addWidget(conclusion);
    buttons->addStretch();

    QVBoxLayout* layout = new QVBoxLayout(screen);
    layout->setContentsMargins(32, 24, 32, 24);
    layout->setSpacing(16);
    layout->addStretch();
    layout->addWidget(heading);
    layout->addWidget(note);
    layout->addLayout(buttons);
    layout->addStretch();
    return screen;
}

BaseScreen* MainWindow::current() const
{
    return screens[static_cast<int>(currentId)];
}

void MainWindow::showScreen(ScreenId screen)
{
    BaseScreen* target = screens[static_cast<int>(screen)];
    if (target == nullptr) {
        return;
    }
    currentId = screen;
    for (int i = 0; i < SCREEN_COUNT; ++i) {
        if (screens[i] != nullptr) {
            QSizePolicy::Policy policy = screens[i] == target ? QSizePolicy::Preferred : QSizePolicy::Ignored;
            screens[i]->setSizePolicy(policy, policy);
        }
    }
    target->refresh();
    stack->setCurrentWidget(target);
    stack->updateGeometry();
    target->setFocus();
    placeNotice();
}

void MainWindow::showNotice(const QString& text, BaseScreen::Notice kind)
{
    char16_t glyph = Kit::Icon::Check;
    const char* tone = "teal";
    if (kind == BaseScreen::Notice::Undone) {
        glyph = Kit::Icon::Undo;
    }
    else if (kind == BaseScreen::Notice::Failed) {
        glyph = Kit::Icon::Error;
        tone = "error";
    }
    noticeIcon->setText(QString(QChar(glyph)));
    Kit::setTone(noticeIcon, tone);
    noticeText->setText(text.toUpper());
    notice->setProperty("state", kind == BaseScreen::Notice::Failed ? "error" : "done");
    Kit::repolish(notice);
    notice->adjustSize();
    placeNotice();
    notice->show();
    notice->raise();
    noticeTimer->start();
}

void MainWindow::placeNotice()
{
    notice->adjustSize();
    if (current() != nullptr && current()->showsUndo()) {
        notice->move(width() - 32 - notice->width(), 150);
    }
    else {
        notice->move((width() - notice->width()) / 2, 12);
    }
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    placeNotice();
}