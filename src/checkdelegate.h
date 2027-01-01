#pragma once

#include <QStyledItemDelegate>

class QTreeWidget;

// Draws packages and other things with a description below the name, and their check boxes in
// the color of what they do, in every style: green installs, blue updates and red removes
class CheckDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    enum Action { NoAction, Install, Update, Remove };
    // Far from the roles that the pages number from Qt::UserRole on.
    // The action of a check box. Without one it looks like all others.
    static constexpr int ActionRole = Qt::UserRole + 100;
    static QColor color(Action action);
    // The description of a package. With it, even if it is empty, there are two lines.
    static constexpr int DescriptionRole = Qt::UserRole + 101;
    static int rowHeight(const QFontMetrics &metrics) { return 2 * metrics.height() + 10; }

    // The list shows one column with two lines. Hides the other columns but those given.
    static void setUpList(QTreeWidget *list, int column, const QList<int> &others = {});

    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    static void paintBox(QPainter *painter, const QStyleOptionViewItem &item, const QRect &indicator, const QColor &color);
    static void paintPackage(QPainter *painter, const QStyleOptionViewItem &item, const QRect &area, const QString &description);
};
