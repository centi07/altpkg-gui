#include "checkdelegate.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>

void CheckDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (!index.data(RemovalRole).toBool() || !index.data(Qt::CheckStateRole).isValid()) {
        return QStyledItemDelegate::paint(painter, option, index);
    }
    QStyleOptionViewItem item = option;
    initStyleOption(&item, index);
    const QStyle *style = item.widget ? item.widget->style() : QApplication::style();
    const QRect indicator = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &item, item.widget);

    // Everything but the box of the style, and there only the background
    painter->save();
    painter->setClipRegion(QRegion(item.rect) - indicator);
    style->drawControl(QStyle::CE_ItemViewItem, &item, painter, item.widget);
    painter->setClipRect(indicator);
    item.features &= ~(QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDecoration);
    item.text.clear();
    style->drawControl(QStyle::CE_ItemViewItem, &item, painter, item.widget);
    painter->setClipping(false);

    const bool isChecked = item.checkState == Qt::Checked;
    const QColor red(0xd3, 0x2f, 0x2f);
    const qreal size = qMin(qMin(indicator.width(), indicator.height()), 18) - 2;
    QRectF box(0, 0, size, size);
    box.moveCenter(QRectF(indicator).center());
    painter->setRenderHint(QPainter::Antialiasing);
    if (!(item.state & QStyle::State_Enabled)) painter->setOpacity(0.5);
    painter->setPen(QPen(red, 1.5));
    painter->setBrush(isChecked ? red : item.palette.color(QPalette::Base));
    painter->drawRoundedRect(box, 2.5, 2.5);
    if (isChecked) {
        QPainterPath mark(box.topLeft() + QPointF(0.22, 0.52) * size);
        mark.lineTo(box.topLeft() + QPointF(0.42, 0.72) * size);
        mark.lineTo(box.topLeft() + QPointF(0.78, 0.3) * size);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(Qt::white, size / 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(mark);
    }
    painter->restore();
}
