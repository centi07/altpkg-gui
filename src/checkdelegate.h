#pragma once

#include <QStyledItemDelegate>

// Draws the check boxes of packages in the color of what they do, in every style: green
// installs, blue updates and red removes
class CheckDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    enum Action { NoAction, Install, Update, Remove };
    // The action of a check box. Without one it looks like all others.
    static constexpr int ActionRole = Qt::UserRole + 1;
    static QColor color(Action action);

    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};
