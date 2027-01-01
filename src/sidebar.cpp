#include "sidebar.h"

#include "panel.h"

#include <QButtonGroup>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

static constexpr int IconSize = 22, Space = 10;

SideButton::SideButton(const QString &icon, const QString &text, QWidget *parent) : QAbstractButton(parent)
{
    const QString symbolic = icon + "-symbolic"_L1;
    QIcon image = QIcon::fromTheme(QIcon::hasThemeIcon(symbolic) ? symbolic : icon);
    image.setIsMask(QIcon::hasThemeIcon(symbolic));
    setIcon(image);
    setText(text);
    setFocusPolicy(Qt::TabFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SideButton::setBadge(const QString &badge)
{
    if (badge == m_badge) return;
    m_badge = badge;
    updateGeometry();
    update();
}

// At least a circle
int SideButton::badgeWidth() const
{
    return qMax(fontMetrics().height() + 2, fontMetrics().horizontalAdvance(m_badge) + Space);
}

QSize SideButton::sizeHint() const
{
    const QFontMetrics metrics = fontMetrics();
    int width = Space + IconSize + Space + metrics.size(Qt::TextShowMnemonic, text()).width() + Space;
    if (!m_badge.isEmpty()) width += badgeWidth() + Space;
    return {width, qMax(IconSize, metrics.height()) + 14};
}

void SideButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor window = palette().color(QPalette::Window), highlight = palette().color(QPalette::Highlight);
    const bool hover = isEnabled() && underMouse();
    if (isChecked() || isDown() || hover) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Panel::mix(highlight, window, isChecked() || isDown() ? 0.35 : 0.15));
        painter.drawRoundedRect(rect(), 6, 6);
    }
    QStyleOption option;
    option.initFrom(this);
    if (hasFocus() && option.state & QStyle::State_KeyboardFocusChange) {
        painter.setPen(highlight);
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
    }

    const auto place = [this](const QRect &area) { return QStyle::visualRect(layoutDirection(), rect(), area); };
    QPixmap image = icon().pixmap(QSize(IconSize, IconSize), devicePixelRatio(), isEnabled() ? QIcon::Normal : QIcon::Disabled);
    if (icon().isMask() && !image.isNull()) {
        // Not every platform does this, and black icons would vanish on a dark background
        QPainter tint(&image);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(QRect({}, QSize(IconSize, IconSize)), palette().color(QPalette::WindowText));
    }
    style()->drawItemPixmap(&painter, place({Space, (height() - IconSize) / 2, IconSize, IconSize}), Qt::AlignCenter, image);
    int right = width() - Space;
    if (!m_badge.isEmpty()) {
        const int size = fontMetrics().height() + 2;
        const int wide = badgeWidth();
        const QRect area = place({right - wide, (height() - size) / 2, wide, size});
        painter.setPen(Qt::NoPen);
        painter.setBrush(highlight);
        painter.drawRoundedRect(area, size / 2.0, size / 2.0);
        painter.setPen(palette().color(QPalette::HighlightedText));
        painter.drawText(area, Qt::AlignCenter, m_badge);
        right -= wide + Space;
    }
    const int left = Space + IconSize + Space;
    const bool underline = style()->styleHint(QStyle::SH_UnderlineShortcut, &option, this);
    style()->drawItemText(&painter, place({left, 0, right - left, height()}),
                          Qt::AlignVCenter | Qt::AlignLeading | (underline ? Qt::TextShowMnemonic : Qt::TextHideMnemonic),
                          palette(), isEnabled(), text(), QPalette::WindowText);
}

SideBar::SideBar(QWidget *parent) : QWidget(parent), m_layout(new QVBoxLayout(this)), m_group(new QButtonGroup(this))
{
    m_layout->setContentsMargins(8, 12, 9, 8);
    m_layout->setSpacing(2);
    m_layout->addStretch();
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    connect(m_group, &QButtonGroup::idClicked, this, &SideBar::setCurrentIndex);
}

int SideBar::addTab(const QString &icon, const QString &text)
{
    const int index = count();
    auto *button = new SideButton(icon, text, this);
    button->setCheckable(true);
    m_group->addButton(button, index);
    m_layout->insertWidget(index, button);
    m_tabs.append(button);
    if (m_current < 0) setCurrentIndex(index);
    return index;
}

void SideBar::setCurrentIndex(int index)
{
    if (index < 0 || index >= count() || index == m_current) return;
    m_current = index;
    m_tabs.at(index)->setChecked(true);
    emit currentChanged(index);
}

void SideBar::setTabNumber(int index, int number)
{
    m_tabs.at(index)->setBadge(number > 0 ? QString::number(number) : QString());
}

void SideBar::addAction(SideButton *button)
{
    m_layout->addWidget(button);
}

void SideBar::paintEvent(QPaintEvent *)
{
    const QColor window = palette().color(QPalette::Window);
    QPainter painter(this);
    painter.fillRect(rect(), Panel::mix(palette().color(QPalette::Base), window, 0.5));
    painter.setPen(Panel::mix(palette().color(QPalette::WindowText), window, 0.18));
    const int edge = layoutDirection() == Qt::RightToLeft ? 0 : width() - 1;
    painter.drawLine(edge, 0, edge, height());
}
