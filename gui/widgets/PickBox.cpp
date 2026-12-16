#include "widgets/PickBox.h"

#include <QPainter>
#include "widgets/UiKit.h"

PickBox::PickBox(QWidget* parent)
    : QComboBox(parent)
{
    setProperty("field", "pick");
    setFont(Kit::font(Kit::Text::LabelSm));
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(30);
    setMinimumContentsLength(8);
    setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void PickBox::addRecord(const QString& id, const QString& name)
{
    addItem(name, id);
}

QString PickBox::currentId() const
{
    return currentData().toString();
}

bool PickBox::selectId(const QString& id)
{
    int index = findData(id);
    if (index < 0) {
        return false;
    }
    setCurrentIndex(index);
    return true;
}

void PickBox::paintEvent(QPaintEvent* event)
{
    QComboBox::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(Kit::iconFont(18));
    painter.setPen(isEnabled() ? Kit::Color::OnSurfaceVariant : Kit::Color::Disabled);
    painter.drawText(QRect(width() - 26, 0, 22, height()), Qt::AlignCenter, QString(QChar(Kit::Icon::ExpandMore)));
}
