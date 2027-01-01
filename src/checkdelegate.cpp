#include "checkdelegate.h"

#include "panel.h"

#include <QApplication>
#include <QHeaderView>
#include <QPainter>
#include <QPainterPath>
#include <QTreeWidget>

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

void CheckDelegate::setUpList(QTreeWidget *list, int column, const QList<int> &others)
{
    list->setRootIsDecorated(false);
    list->setProperty("_breeze_force_frame", true);  // Breeze leaves it out next to a splitter
    list->setUniformRowHeights(true);
    list->setMouseTracking(true);
    list->setItemDelegateForColumn(column, new CheckDelegate(list));
    list->header()->setStretchLastSection(false);
    list->header()->setSectionResizeMode(column, QHeaderView::Stretch);
    for (int i = 0; i < list->columnCount(); i++) list->setColumnHidden(i, i != column && !others.contains(i));
    list->setHeaderHidden(others.isEmpty());
}

QSize CheckDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    if (index.data(DescriptionRole).isValid()) size.setHeight(rowHeight(option.fontMetrics));
    return size;
}

void CheckDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QColor color = CheckDelegate::color(Action(index.data(ActionRole).toInt()));
    const QVariant description = index.data(DescriptionRole);
    if (!color.isValid() && description.isValid()) color = option.palette.color(QPalette::Highlight);
    const bool hasBox = color.isValid() && index.data(Qt::CheckStateRole).isValid();
    if (!hasBox && !description.isValid()) {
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

    if (description.isValid()) {
        // Styles move the text a little if it is too long
        const int left = hasBox ? (item.direction == Qt::RightToLeft ? item.rect.right() - indicator.left() : indicator.right() - item.rect.left()) : 2;
        QRect area = item.rect.adjusted(left + 8, 0, 0, 0);
        if (!item.icon.isNull()) {
            const QRect place(area.left(), area.center().y() - 10, 22, 22);
            item.icon.paint(painter, QStyle::visualRect(item.direction, item.rect, place));
            area.setLeft(place.right() + 10);
        }
        // Bold, unless the list uses it for something else
        const QVariant font = index.data(Qt::FontRole);
        if (!font.isValid()) item.font.setBold(true);
        paintPackage(painter, item, area, description.toString());
        painter->restore();
        if (hasBox) paintBox(painter, item, indicator, color);
        return;
    }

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

    painter->restore();
    paintBox(painter, item, indicator, color);
}

void CheckDelegate::paintBox(QPainter *painter, const QStyleOptionViewItem &item, const QRect &indicator, const QColor &color)
{
    painter->save();
    const bool isChecked = item.checkState == Qt::Checked;
    // On whole pixels, so that the thin frame of an empty box is not pale
    const int size = qMin(qMin(indicator.width(), indicator.height()), 18) - 2;
    const QRectF box(indicator.x() + (indicator.width() - size) / 2, indicator.y() + (indicator.height() - size) / 2, size, size);
    painter->setRenderHint(QPainter::Antialiasing);
    if (!(item.state & QStyle::State_Enabled)) painter->setOpacity(0.5);
    // A whole list of bright boxes would be too much
    const QColor base = item.palette.color(QPalette::Base);
    const bool bright = isChecked || item.state & (QStyle::State_MouseOver | QStyle::State_Selected);
    painter->setPen(QPen(bright ? color : Panel::mix(color, base, 0.6), 2));
    painter->setBrush(isChecked ? color : base);
    painter->drawRoundedRect(box, 2.5, 2.5);
    if (item.checkState == Qt::PartiallyChecked) {
        painter->drawLine(box.topLeft() + QPointF(0.28, 0.5) * size, box.topLeft() + QPointF(0.72, 0.5) * size);
    }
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

// "category/name" with the name in bold, and the description below it
void CheckDelegate::paintPackage(QPainter *painter, const QStyleOptionViewItem &item, const QRect &area, const QString &description)
{
    const QPalette::ColorGroup group = !(item.state & QStyle::State_Enabled) ? QPalette::Disabled
                                       : !(item.state & QStyle::State_Active) ? QPalette::Inactive : QPalette::Active;
    const bool selected = item.state & QStyle::State_Selected;
    // Gray for updates that are held back
    const QColor color = selected ? item.palette.color(group, QPalette::HighlightedText) : item.palette.color(group, QPalette::Text);
    QColor pale = color;
    pale.setAlphaF(color.alphaF() * 0.65);
    const QFont bold = item.font;
    QFont normal = bold;
    normal.setBold(false);
    const QFontMetrics metrics(normal);
    const int line = metrics.height(), top = item.rect.top() + (item.rect.height() - 2 * line - 2) / 2;
    // A name alone is in the middle
    const QRect first(area.left(), description.isEmpty() ? item.rect.top() + (item.rect.height() - line) / 2 : top, item.rect.right() - area.left() - 6, line), second = first.translated(0, line + 2);

    const qsizetype slash = item.text.contains(u' ') ? 0 : item.text.indexOf(u'/') + 1;
    const QString category = item.text.left(slash);
    const int width = qMin(metrics.horizontalAdvance(category), first.width());
    const auto draw = [&](const QFont &font, const QColor &pen, const QRect &place, const QString &text) {
        painter->setFont(font);
        painter->setPen(pen);
        painter->drawText(QStyle::visualRect(item.direction, item.rect, place), Qt::AlignVCenter | Qt::TextSingleLine,
                          QFontMetrics(font).elidedText(text, Qt::ElideRight, place.width()));
    };
    if (slash > 0) draw(normal, pale, first, category);
    draw(bold, color, first.adjusted(width, 0, 0, 0), item.text.mid(slash));
    draw(normal, pale, second, description);
}
