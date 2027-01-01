#pragma once

#include <QColor>
#include <QWidget>

// A box with round corners in the colors of the desktop, or with a tint for messages
class Panel : public QWidget
{
    Q_OBJECT

public:
    explicit Panel(const QColor &tint = {}, QWidget *parent = nullptr);

    // Space around the box that belongs to this widget, so that it goes away with it. Sets
    // the margins of the layout, which has to be there already.
    void setOuterMargins(const QMargins &margins);

    // Two colors of the palette, or others, mixed
    static QColor mix(const QColor &color, const QColor &background, qreal amount);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_tint;
    QMargins m_outer;
};
