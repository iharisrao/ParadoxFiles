#include "widgets/CaseCard.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include "widgets/UiKit.h"

CaseCard::CaseCard(bool largeCard, QWidget* parent)
    : QFrame(parent),
      large(largeCard),
      tagLabel(nullptr),
      titleLabel(nullptr),
      summaryLabel(nullptr),
      idValue(nullptr),
      difficultyValue(nullptr),
      statusValue(nullptr),
      metaLabel(nullptr),
      folderBox(nullptr),
      clip(nullptr)
{
    setAttribute(Qt::WA_StyledBackground);
    setProperty("look", large ? "case-main" : "case-side");
    if (large) {
        buildLarge();
    } else {
        buildSmall();
    }
}

void CaseCard::buildLarge()
{
    setFixedWidth(376);

    tagLabel = Kit::tag(QString(), "case");
    titleLabel = Kit::label(QString(), Kit::Text::Banner);
    titleLabel->setWordWrap(true);

    QVBoxLayout* heading = new QVBoxLayout;
    heading->setSpacing(6);
    heading->addWidget(tagLabel, 0, Qt::AlignLeft);
    heading->addWidget(titleLabel);

    folderBox = new QFrame;
    folderBox->setProperty("look", "avatar");
    folderBox->setAttribute(Qt::WA_StyledBackground);
    folderBox->setFixedSize(58, 58);
    QVBoxLayout* folderLayout = new QVBoxLayout(folderBox);
    folderLayout->setContentsMargins(0, 0, 0, 0);
    folderLayout->addWidget(Kit::icon(Kit::Icon::NewFolder, 24, "teal"), 0, Qt::AlignCenter);

    QHBoxLayout* top = new QHBoxLayout;
    top->setSpacing(12);
    top->addLayout(heading, 1);
    top->addWidget(folderBox, 0, Qt::AlignTop);

    summaryLabel = Kit::paragraph(QString(), Kit::Text::BodyMd);

    QGridLayout* fields = new QGridLayout;
    fields->setHorizontalSpacing(12);
    fields->setVerticalSpacing(2);
    fields->addWidget(Kit::label("CASE ID", Kit::Text::LabelSm, "muted"), 0, 0);
    fields->addWidget(Kit::label("DIFFICULTY", Kit::Text::LabelSm, "muted"), 0, 1);
    fields->addWidget(Kit::label("STATUS", Kit::Text::LabelSm, "muted"), 0, 2);
    idValue = Kit::label(QString(), Kit::Text::BodyMd, "teal");
    difficultyValue = Kit::label(QString(), Kit::Text::BodyMd);
    statusValue = Kit::label(QString(), Kit::Text::BodyMd);
    fields->addWidget(idValue, 1, 0);
    fields->addWidget(difficultyValue, 1, 1);
    fields->addWidget(statusValue, 1, 2);
    fields->setColumnStretch(0, 1);
    fields->setColumnStretch(1, 1);
    fields->setColumnStretch(2, 1);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(0);
    layout->addLayout(top);
    layout->addSpacing(10);
    layout->addWidget(Kit::divider());
    layout->addSpacing(12);
    layout->addWidget(summaryLabel);
    layout->addSpacing(14);
    layout->addWidget(Kit::divider());
    layout->addSpacing(12);
    layout->addLayout(fields);

    clip = Kit::paperclip(this);
}

void CaseCard::buildSmall()
{
    setFixedSize(178, 94);

    tagLabel = Kit::label(QString(), Kit::Text::LabelSm, "muted");
    titleLabel = Kit::label(QString(), Kit::Text::LabelMd);
    QFont titleFont = Kit::font(Kit::Text::LabelLg);
    titleFont.setPixelSize(14);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.4);
    titleLabel->setFont(titleFont);
    metaLabel = Kit::label(QString(), Kit::Text::LabelSm, "muted");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 12, 12);
    layout->setSpacing(3);
    layout->addStretch();
    layout->addWidget(tagLabel);
    layout->addWidget(titleLabel);
    layout->addWidget(metaLabel);
    layout->addStretch();
}

void CaseCard::setCase(const CaseRecord& record)
{
    QString number = "CASE " + Kit::digitsOf(record.caseId);
    tagLabel->setText(number);

    if (large) {
        titleLabel->setText(Kit::qs(record.title).toUpper());
        Kit::setParagraph(summaryLabel, "\"" + Kit::qs(record.summary) + "\"", Kit::Text::BodyMd);
        idValue->setText(Kit::qs(record.caseId));
        difficultyValue->setText(Kit::qs(record.difficulty));
        statusValue->setText(Kit::qs(record.status));
        folderBox->show();
        return;
    }

    QString title = QFontMetrics(titleLabel->font()).elidedText(Kit::qs(record.title), Qt::ElideRight, 150);
    titleLabel->setText(title);
    metaLabel->setText(QString("%1 · %2").arg(Kit::qs(record.difficulty), Kit::qs(record.status)).toUpper());
}

void CaseCard::setEmpty(const QString& text)
{
    tagLabel->setText(large ? "EMPTY" : QString());
    titleLabel->setText(text);
    if (large) {
        Kit::setParagraph(summaryLabel, "Add a case to start the circular list.", Kit::Text::BodyMd);
        idValue->setText("-");
        difficultyValue->setText("-");
        statusValue->setText("-");
    } else {
        metaLabel->clear();
    }
}

void CaseCard::resizeEvent(QResizeEvent* event)
{
    QFrame::resizeEvent(event);
    if (clip != nullptr && folderBox != nullptr) {
        QPoint corner = folderBox->geometry().topRight();
        clip->move(corner.x() - 14, corner.y() - 6);
        clip->raise();
    }
}
