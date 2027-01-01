#pragma once

#include <QStyledItemDelegate>

// Draws the check boxes that remove a package in red, in every style
class CheckDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    // True for the check boxes that remove something
    static constexpr int RemovalRole = Qt::UserRole + 1;

    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};
