#pragma once

#include <QAbstractButton>

class QButtonGroup;
class QVBoxLayout;

// A line in the side bar: an icon, a text and maybe a number
class SideButton : public QAbstractButton
{
    Q_OBJECT

public:
    // Prefers the symbolic icon with this name, in the color of the text
    SideButton(const QString &icon, const QString &text, QWidget *parent = nullptr);

    void setBadge(const QString &badge);
    QString badge() const { return m_badge; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int badgeWidth() const;

    QString m_badge;
};

// Switches between the pages, like a tab bar
class SideBar : public QWidget
{
    Q_OBJECT

public:
    explicit SideBar(QWidget *parent = nullptr);

    int addTab(const QString &icon, const QString &text);
    int count() const { return int(m_tabs.size()); }
    int currentIndex() const { return m_current; }
    void setCurrentIndex(int index);
    bool isTabVisible(int index) const { return !m_tabs.at(index)->isHidden(); }
    void setTabVisible(int index, bool visible) { m_tabs.at(index)->setVisible(visible); }
    // A number behind the text, nothing for 0
    void setTabNumber(int index, int number);
    QString tabNumber(int index) const { return m_tabs.at(index)->badge(); }
    // Below the tabs, at the bottom
    void addAction(SideButton *button);

signals:
    void currentChanged(int index);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVBoxLayout *m_layout;
    QButtonGroup *m_group;
    QList<SideButton *> m_tabs;
    int m_current = -1;
};
