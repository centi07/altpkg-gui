#pragma once

#include "altpkg.h"

#include <QWidget>

class QFormLayout;
class QLabel;

// Shows everything known about one package
class DetailsPane : public QWidget
{
    Q_OBJECT

public:
    explicit DetailsPane(QWidget *parent = nullptr);

    void setPackage(const Package *package);

private:
    void show(const Package &package);
    QLabel *addField(QFormLayout *form, const QString &label, const QString &name);

    Altpkg m_altpkg;
    Package m_package;
    QWidget *m_content;
    QLabel *m_hint;
    QLabel *m_name;
    QLabel *m_description;
    QLabel *m_installed;
    QLabel *m_available;
    QLabel *m_repository;
    QLabel *m_homepage;
};
