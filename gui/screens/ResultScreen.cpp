#include "screens/ResultScreen.h"

#include <QLabel>
#include <QPainter>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include "widgets/Panel.h"
#include "widgets/UiKit.h"

class CaseStamp : public QWidget
{
public:
    explicit CaseStamp(QWidget* parent = nullptr)
        : QWidget(parent),
          solved(true)
    {
        setFixedSize(360, 118);
    }

    void setSolved(bool value)
    {
        solved = value;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::TextAntialiasing);
        QColor tone = solved ? Kit::Color::Primary : Kit::Color::Error;

        painter.translate(width() / 2.0, height() / 2.0);
        painter.rotate(-3.5);
        QRectF box(-158, -49, 316, 98);
        QColor fill = Kit::Color::Background;
        fill.setAlpha(140);
        painter.setBrush(fill);
        painter.setPen(QPen(tone, 3.5));
        painter.drawRect(box);

        QFont font = Kit::font(Kit::Text::Banner);
        font.setPixelSize(46);
        font.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
        painter.setFont(font);
        painter.setPen(tone);
        painter.drawText(box, Qt::AlignCenter, solved ? "CASE SOLVED" : "NOT PROVEN");
    }

private:
    bool solved;
};

ResultScreen::ResultScreen(CaseManager& caseManager, QWidget* parent)
    : BaseScreen(caseManager, parent)
{
    setBackTarget(ScreenId::CaseArchives);
    setBackground(":/assets/backgrounds/bg_office.jpg", 0.58);

    Panel* panel = new Panel;
    panel->setFixedWidth(734);

    caseLabel = Kit::label(QString(), Kit::Text::Title, "muted");
    QFont caseFont = caseLabel->font();
    caseFont.setPixelSize(14);
    caseLabel->setFont(caseFont);
    caseLabel->setAlignment(Qt::AlignCenter);

    stamp = new CaseStamp;

    mismatch = Kit::label("YOUR CONCLUSION DOES NOT MATCH THE EVIDENCE.", Kit::Text::LabelMd, "error");
    QFont mismatchFont = mismatch->font();
    mismatchFont.setWeight(QFont::Bold);
    mismatch->setFont(mismatchFont);
    mismatch->setProperty("look", "pill");
    mismatch->setAlignment(Qt::AlignCenter);
    mismatch->setContentsMargins(16, 6, 16, 6);

    Panel* explanationBox = new Panel("inset");
    explanationText = Kit::paragraph(QString(), Kit::Text::BodySm);
    QVBoxLayout* explanationLayout = new QVBoxLayout(explanationBox);
    explanationLayout->setContentsMargins(22, 18, 22, 18);
    explanationLayout->addWidget(explanationText);

    QPushButton* returnButton = Kit::button("RETURN TO ARCHIVES", "primary");
    returnButton->setMinimumSize(212, 52);
    connect(returnButton, &QPushButton::clicked, this, [this]() { emit navigateTo(ScreenId::CaseArchives); });

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(34, 30, 34, 34);
    layout->setSpacing(0);
    layout->addWidget(caseLabel);
    layout->addSpacing(14);
    layout->addWidget(stamp, 0, Qt::AlignHCenter);
    layout->addSpacing(12);
    layout->addWidget(mismatch, 0, Qt::AlignHCenter);
    layout->addSpacing(18);
    layout->addWidget(explanationBox);
    layout->addSpacing(32);
    layout->addWidget(returnButton, 0, Qt::AlignHCenter);

    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(16, 16, 16, 16);
    QHBoxLayout* middle = new QHBoxLayout;
    middle->addStretch();
    middle->addWidget(panel);
    middle->addStretch();

    page->addStretch(1);
    page->addLayout(middle);
    page->addStretch(1);

    showResult(false, "NO CASE", "Submit a conclusion to see the result.");
}

void ResultScreen::showResult(bool correct, const QString& caseLine, const QString& explanation)
{
    caseLabel->setText(caseLine);
    stamp->setSolved(correct);
    mismatch->setVisible(!correct);
    Kit::setParagraph(explanationText, explanation, Kit::Text::BodySm);
}
