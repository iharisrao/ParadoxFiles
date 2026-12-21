#include "screens/CharacterIntroScreen.h"

#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include "widgets/BrushBanner.h"
#include "widgets/Panel.h"
#include "widgets/Portrait.h"
#include "widgets/Sound.h"
#include "widgets/UiKit.h"

namespace
{
    const int CARD_GAP = 40;
    const int DIALOGUE_HEIGHT = 300;
}

CharacterIntroScreen::CharacterIntroScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent),
      typed(0),
      current(0),
      total(0)
{
    setBackTarget(ScreenId::CaseIntro);
    setBackground(":/assets/backgrounds/bg_office.jpg", 0.4);
    setFocusPolicy(Qt::StrongFocus);

    QLabel* kicker = Kit::label("THE PEOPLE OF THIS CASE", Kit::Text::LabelMd, "teal");
    caseTitle = Kit::label(QString(), Kit::Text::Display);
    QVBoxLayout* titleBlock = new QVBoxLayout;
    titleBlock->setSpacing(0);
    titleBlock->addWidget(kicker);
    titleBlock->addWidget(caseTitle);

    counter = Kit::label(QString(), Kit::Text::LabelLg);
    QPushButton* skip = Kit::button("SKIP INTRODUCTIONS", "secondary");
    connect(skip, &QPushButton::clicked, this, [this]() { finish(); });
    QHBoxLayout* top = new QHBoxLayout;
    top->addLayout(titleBlock, 1);
    top->addWidget(counter, 0, Qt::AlignVCenter);
    top->addSpacing(16);
    top->addWidget(skip, 0, Qt::AlignVCenter);

    stage = new QWidget;
    stage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    portrait = new Portrait(stage);
    cardFade = new QGraphicsOpacityEffect(portrait);
    portrait->setGraphicsEffect(cardFade);

    dialogue = new Panel("panel", stage);
    dialogueFade = new QGraphicsOpacityEffect(dialogue);
    dialogue->setGraphicsEffect(dialogueFade);
    nameBanner = new BrushBanner;
    roleLabel = Kit::label(QString(), Kit::Text::LabelMd, "muted");
    quoteLabel = new QLabel;
    quoteLabel->setWordWrap(true);
    QFont quoteFont = Kit::font(Kit::Text::BodyMd);
    quoteFont.setPixelSize(20);
    quoteLabel->setFont(quoteFont);
    quoteLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    quoteLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    noteLabel = Kit::paragraph(QString(), Kit::Text::BodySm, "muted");
    nameLabel = Kit::label(QString(), Kit::Text::LabelSm, "teal");
    QVBoxLayout* dialogueLayout = new QVBoxLayout(dialogue);
    dialogueLayout->setContentsMargins(24, 22, 24, 20);
    dialogueLayout->setSpacing(10);
    dialogueLayout->addWidget(nameBanner);
    dialogueLayout->addWidget(roleLabel);
    dialogueLayout->addWidget(quoteLabel, 1);
    dialogueLayout->addWidget(Kit::divider());
    dialogueLayout->addWidget(nameLabel);
    dialogueLayout->addWidget(noteLabel);

    QLabel* hint = Kit::label("CLICK ANYWHERE OR PRESS SPACE TO CONTINUE", Kit::Text::LabelSm, "muted");
    nextButton = Kit::button("NEXT", "primary", Kit::Text::LabelLg);
    nextButton->setMinimumWidth(200);
    connect(nextButton, &QPushButton::clicked, this, [this]() { advance(); });
    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(hint, 0, Qt::AlignVCenter);
    bottom->addStretch();
    bottom->addWidget(nextButton);

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(48, 32, 48, 24);
    page->setSpacing(16);
    page->addLayout(top);
    page->addWidget(stage, 1);
    page->addWidget(Kit::divider());
    page->addLayout(bottom);

    typer = new QTimer(this);
    typer->setInterval(18);
    connect(typer, &QTimer::timeout, this, [this]() { typeStep(); });
}

void CharacterIntroScreen::refresh()
{
    CaseRecord record;
    caseTitle->setText(currentCase(record) ? Kit::qs(record.title).toUpper() : QString("NO CASE OPEN"));
    total = manager.people().count(manager.openCaseId());
    BaseScreen::refresh();
    if (total == 0) {
        QTimer::singleShot(0, this, [this]() { finish(); });
        return;
    }
    showPerson(0);
    setFocus();
}

void CharacterIntroScreen::goBack()
{
    typer->stop();
    BaseScreen::goBack();
}

void CharacterIntroScreen::placeCard()
{
    layout()->activate();
    int dialogueWidth = qMin(620, stage->width() - portrait->width() - CARD_GAP - 40);
    int left = (stage->width() - portrait->width() - CARD_GAP - dialogueWidth) / 2;
    portrait->move(left, (stage->height() - portrait->height()) / 2);
    dialogue->setGeometry(left + portrait->width() + CARD_GAP, (stage->height() - DIALOGUE_HEIGHT) / 2, dialogueWidth, DIALOGUE_HEIGHT);
}

void CharacterIntroScreen::resizeEvent(QResizeEvent* event)
{
    BaseScreen::resizeEvent(event);
    placeCard();
}

void CharacterIntroScreen::showPerson(int index)
{
    Person person;
    if (!manager.people().getAt(manager.openCaseId(), index, person)) {
        finish();
        return;
    }
    current = index;
    bool suspect = person.type == "Suspect";
    QString name = Kit::qs(person.name);
    QString role = Kit::qs(person.role);

    portrait->setPerson(Kit::qs(manager.openCaseId() + "_" + person.personId), name, suspect);
    nameBanner->setText(name.toUpper());
    roleLabel->setText(QString("%1 · %2 · %3").arg(Kit::qs(person.personId), role.toUpper(), suspect ? "SUSPECT" : "WITNESS"));
    Kit::setTone(roleLabel, suspect ? "error" : "teal");

    fullQuote = role.isEmpty() ? QString("My name is %1.").arg(name) : QString("My name is %1. I'm the %2.").arg(name, role.toLower());
    if (suspect && !person.statement.empty()) {
        fullQuote += " " + Kit::qs(person.statement);
    } else if (!suspect) {
        fullQuote += " If you want to know what I saw, find me in the interview room.";
    }
    fullQuote = QString(QChar(0x201C)) + fullQuote + QChar(0x201D);
    typed = 0;
    quoteLabel->clear();
    nameLabel->setText("DETECTIVE'S NOTE");
    Kit::setParagraph(noteLabel, person.description.empty() ? QString("Nothing on file yet.") : Kit::qs(person.description), Kit::Text::BodySm);

    counter->setText(QString("%1 / %2").arg(index + 1).arg(total));
    nextButton->setText(index + 1 < total ? "NEXT" : "ENTER THE ROOM");

    cardFade->setOpacity(0.0);
    dialogueFade->setOpacity(0.0);
    QTimer::singleShot(0, this, [this]() { animateIn(); });
}

void CharacterIntroScreen::animateIn()
{
    placeCard();
    QPoint home = portrait->pos();
    QPropertyAnimation* slide = new QPropertyAnimation(portrait, "pos", this);
    slide->setDuration(550);
    slide->setStartValue(home - QPoint(320, 0));
    slide->setEndValue(home);
    slide->setEasingCurve(QEasingCurve::OutCubic);
    slide->start(QAbstractAnimation::DeleteWhenStopped);

    QPropertyAnimation* cardIn = new QPropertyAnimation(cardFade, "opacity", this);
    cardIn->setDuration(450);
    cardIn->setStartValue(0.0);
    cardIn->setEndValue(1.0);
    cardIn->start(QAbstractAnimation::DeleteWhenStopped);

    QPropertyAnimation* talkIn = new QPropertyAnimation(dialogueFade, "opacity", this);
    talkIn->setDuration(700);
    talkIn->setStartValue(0.0);
    talkIn->setEndValue(1.0);
    talkIn->start(QAbstractAnimation::DeleteWhenStopped);

    typer->start();
}

void CharacterIntroScreen::typeStep()
{
    typed = qMin(typed + 1, static_cast<int>(fullQuote.size()));
    quoteLabel->setText(fullQuote.left(typed));
    if (typed % 3 == 0 && !fullQuote.at(typed - 1).isSpace()) {
        Sound::play(Sound::Effect::Tick);
    }
    if (typed >= fullQuote.size()) {
        typer->stop();
    }
}

void CharacterIntroScreen::advance()
{
    if (typer->isActive()) {
        typer->stop();
        typed = static_cast<int>(fullQuote.size());
        quoteLabel->setText(fullQuote);
        return;
    }
    if (current + 1 < total) {
        showPerson(current + 1);
    } else {
        finish();
    }
}

void CharacterIntroScreen::finish()
{
    typer->stop();
    emit navigateTo(ScreenId::InvestigationRoom);
}

void CharacterIntroScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Right) {
        advance();
    } else {
        BaseScreen::keyPressEvent(event);
    }
}

void CharacterIntroScreen::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        advance();
    }
    BaseScreen::mousePressEvent(event);
}
