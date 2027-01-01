#pragma once

#include <QWidget>

class QLabel;

// An icon and a text in the middle, instead of a list with nothing in it
class EmptyState : public QWidget
{
    Q_OBJECT

public:
    explicit EmptyState(const QString &icon, QWidget *parent = nullptr);

    void setText(const QString &text);

private:
    QLabel *m_text;
};
