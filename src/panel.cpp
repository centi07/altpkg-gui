#include "panel.h"

#include <QLayout>
#include <QPainter>

Panel::Panel(const QColor &tint, QWidget *parent) : QWidget(parent), m_tint(tint) {}

void Panel::setOuterMargins(const QMargins &margins)
{
    m_outer = margins;
    if (layout()) layout()->setContentsMargins(margins + QMargins(12, 8, 12, 8));
}

QColor Panel::mix(const QColor &color, const QColor &background, qreal amount)
{
    const auto part = [amount](int a, int b) { return int(a * amount + b * (1 - amount)); };
    return {part(color.red(), background.red()), part(color.green(), background.green()), part(color.blue(), background.blue())};
}

void Panel::paintEvent(QPaintEvent *)
{
    const QColor window = palette().color(QPalette::Window);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(m_tint.isValid() ? mix(m_tint, window, 0.6) : mix(palette().color(QPalette::WindowText), window, 0.18));
    painter.setBrush(m_tint.isValid() ? mix(m_tint, window, 0.18) : mix(palette().color(QPalette::Base), window, 0.6));
    painter.drawRoundedRect(QRectF(rect().marginsRemoved(m_outer)).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
}
