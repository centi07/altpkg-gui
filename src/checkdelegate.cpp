#include "checkdelegate.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>

QColor CheckDelegate::color(Action action)
{
    switch (action) {
    case NoAction: break;
    case Install: return {0x38, 0x8e, 0x3c};
    case Update: return {0x19, 0x76, 0xd2};
    case Remove: return {0xd3, 0x2f, 0x2f};
    }
    return {};
}

void CheckDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QColor color = CheckDelegate::color(Action(index.data(ActionRole).toInt()));
    if (!color.isValid() || !index.data(Qt::CheckStateRole).isValid()) {
        return QStyledItemDelegate::paint(painter, option, index);
    }
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    const QStyle *style = item.widget ? item.widget->style() : QApplication::style();
    const QRect indicator = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &item, item.widget);

    const QRect text = style->subElementRect(QStyle::SE_ItemViewItemText, &item, item.widget);

    // First only the background. Styles set a clip of their own, so the box of the style
    // cannot be cut out.
    painter->save();
    QStyleOptionViewItem background = item;
    background.features &= ~(QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDecoration
                             | QStyleOptionViewItem::HasDisplay);
    background.text.clear();
    background.icon = {};
    style->drawControl(QStyle::CE_ItemViewItem, &background, painter, item.widget);

    // Then the icon and the text at their usual place, without a second background
    QStyleOptionViewItem content = item;
    content.features &= ~(QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::Alternate);
    content.backgroundBrush = Qt::NoBrush;
    content.state &= ~(QStyle::State_Selected | QStyle::State_MouseOver | QStyle::State_HasFocus);
    if (item.state & QStyle::State_Selected) {
        for (const auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            content.palette.setBrush(group, QPalette::Text, item.palette.brush(group, QPalette::HighlightedText));
        }
    }
    const QRect moved = style->subElementRect(QStyle::SE_ItemViewItemText, &content, item.widget);
    if (item.direction == Qt::RightToLeft) {
        content.rect.setRight(content.rect.right() + text.right() - moved.right());
    } else {
        content.rect.setLeft(content.rect.left() + text.left() - moved.left());
    }
    style->drawControl(QStyle::CE_ItemViewItem, &content, painter, item.widget);

    const bool isChecked = item.checkState == Qt::Checked;
    // On whole pixels, so that the thin frame of an empty box is not pale
    const int size = qMin(qMin(indicator.width(), indicator.height()), 18) - 2;
    const QRectF box(indicator.x() + (indicator.width() - size) / 2, indicator.y() + (indicator.height() - size) / 2, size, size);
    painter->setRenderHint(QPainter::Antialiasing);
    if (!(item.state & QStyle::State_Enabled)) painter->setOpacity(0.5);
    painter->setPen(QPen(color, 2));
    painter->setBrush(isChecked ? color : item.palette.color(QPalette::Base));
    painter->drawRoundedRect(box, 2.5, 2.5);
    if (isChecked) {
        QPainterPath mark(box.topLeft() + QPointF(0.22, 0.52) * size);
        mark.lineTo(box.topLeft() + QPointF(0.42, 0.72) * size);
        mark.lineTo(box.topLeft() + QPointF(0.78, 0.3) * size);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(Qt::white, size / 7.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(mark);
    }
    painter->restore();
}
