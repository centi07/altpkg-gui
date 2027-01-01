#include "detailspane.h"

#include <QClipboard>
#include <QFormLayout>
#include <QGuiApplication>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// Texts come from package repositories, so never treat them as HTML
static QLabel *plainLabel(const QString &name)
{
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

static QString link(const QString &address)
{
    const QUrl url(address, QUrl::StrictMode);
    const bool web = url.isValid() && (url.scheme() == "https"_L1 || url.scheme() == "http"_L1);
    // Short, and long addresses may wrap after a slash
    QString shown = address;
    if (web) shown.remove(0, url.scheme().size() + 3);
    while (web && shown.endsWith(u'/')) shown.chop(1);
    const QString text = shown.toHtmlEscaped().replace(u'/', u"/\u200B"_s);
    return web ? u"<a href=\"%1\">%2</a>"_s.arg(QString::fromUtf8(url.toEncoded()).toHtmlEscaped(), text) : text;
}

DetailsPane::DetailsPane(QWidget *parent)
    : QWidget(parent), m_content(new QWidget), m_hint(new QLabel(tr("Select a package to see its details.")))
{
    m_hint->setWordWrap(true);
    m_hint->setAlignment(Qt::AlignCenter);
    m_hint->setEnabled(false);

    m_icon = new QLabel;
    m_category = plainLabel(u"packageCategory"_s);
    m_category->setForegroundRole(QPalette::PlaceholderText);
    m_name = plainLabel(u"name"_s);
    QFont font = m_name->font();
    font.setPointSizeF(font.pointSizeF() * 1.4);
    font.setBold(true);
    m_name->setFont(font);
    m_description = plainLabel(u"description"_s);

    auto *form = m_form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setLabelAlignment(Qt::AlignLeading | Qt::AlignTop);
    form->setHorizontalSpacing(12);
    m_installed = addField(form, tr("Installed:"), u"installed"_s);
    m_available = addField(form, tr("Available:"), u"available"_s);
    m_heldBy = addField(form, tr("Held back by:"), u"heldBy"_s);
    m_heldBy->setToolTip(tr("These packages need the installed version"));
    m_repository = addField(form, tr("Repository:"), u"repository"_s);
    m_homepage = addField(form, tr("Homepage:"), u"homepage"_s);
    m_homepage->setTextFormat(Qt::RichText);
    m_homepage->setTextInteractionFlags(Qt::TextBrowserInteraction);
    m_homepage->setOpenExternalLinks(true);

    m_install = new QPushButton(QIcon::fromTheme(u"list-add"_s), tr("I&nstall"));
    m_install->setObjectName("install"_L1);
    m_install->setDefault(true);
    m_update = new QPushButton(QIcon::fromTheme(u"system-software-update"_s), tr("U&pdate"));
    m_update->setObjectName("update"_L1);
    m_update->setDefault(true);
    m_update->setToolTip(tr("Updates only this package and what it needs"));
    m_remove = new QPushButton(QIcon::fromTheme(u"list-remove"_s), tr("&Remove"));
    m_remove->setObjectName("remove"_L1);
    m_more = new QPushButton(QIcon::fromTheme(u"documentinfo"_s), tr("&More…"));
    m_more->setObjectName("more"_L1);
    m_more->setToolTip(tr("Shows its USE flags to change them, its files, which packages need it, and its history"));
    m_more->hide();
    connect(m_more, &QPushButton::clicked, this, [this] { emit moreRequested(m_package.name, !m_package.installed.isEmpty()); });
    connect(m_install, &QPushButton::clicked, this, [this] {
        if (m_package.testing.isEmpty()) {
            emit installRequested(m_package.name);
        } else {
            emit testingRequested(m_package.name);
        }
    });
    connect(m_update, &QPushButton::clicked, this, [this] { emit updateRequested(m_package.name); });
    connect(m_remove, &QPushButton::clicked, this, [this] { emit removeRequested(m_package.name); });

    auto *content = new QVBoxLayout(m_content);
    content->setContentsMargins({});
    auto *names = new QVBoxLayout;
    names->setSpacing(0);
    names->addWidget(m_category);
    names->addWidget(m_name);
    auto *title = new QHBoxLayout;
    title->setSpacing(12);
    title->addWidget(m_icon, 0, Qt::AlignTop);
    title->addLayout(names, 1);
    content->addLayout(title);
    content->addSpacing(4);
    content->addWidget(m_description);
    content->addSpacing(8);
    content->addLayout(form);
    content->addSpacing(12);
    content->addWidget(m_install);
    content->addWidget(m_update);
    content->addWidget(m_remove);
    content->addWidget(m_more);
    content->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 12);
    layout->addWidget(m_hint, 1);
    layout->addWidget(m_content, 1);
    m_content->hide();

    connect(&m_altpkg, &Altpkg::finished, this, [this](const QJsonArray &result) {
        for (const Package &package : parsePackages(result)) {
            if (package.name == m_package.name) return show(package);
        }
    });
}

QLabel *DetailsPane::addField(QFormLayout *form, const QString &label, const QString &name)
{
    QLabel *field = plainLabel(name);
    auto *title = new QLabel(label);
    title->setForegroundRole(QPalette::PlaceholderText);
    form->addRow(title, field);
    return field;
}

void DetailsPane::setPackage(const Package *package)
{
    m_altpkg.cancel();
    m_hint->setVisible(!package);
    m_content->setVisible(package != nullptr);
    if (!package) return;
    show(*package);
    // A search on Arch does not know the homepage, 'info' does
    if (package->homepage.isEmpty()) m_altpkg.query({u"info"_s}, {package->name});
}

void DetailsPane::show(const Package &package)
{
    m_package = package;
    const auto orDash = [](const QString &text) { return text.isEmpty() ? u"–"_s : text; };
    const auto withOrigin = [](const QString &version, const QString &origin) {
        if (origin == "binary"_L1) return u"%1 (bin)"_s.arg(version);
        if (origin == "source"_L1) return u"%1 (src)"_s.arg(version);
        return origin.isEmpty() ? version : u"%1 (%2)"_s.arg(version, originName(origin));
    };
    // "category/name" on Gentoo. Programs often have an icon with their name.
    const qsizetype slash = package.name.indexOf(u'/');
    const QString name = package.name.mid(slash + 1);
    m_category->setText(package.name.left(qMax(slash, 0)));
    m_category->setVisible(slash > 0);
    m_name->setText(name);
    m_icon->setPixmap(QIcon::fromTheme(name, QIcon::fromTheme(u"package-x-generic"_s)).pixmap(QSize(48, 48), devicePixelRatio()));
    m_description->setText(package.description);
    m_installed->setText(package.installed.isEmpty() ? tr("no")
                                                     : withOrigin(package.installed.join(", "_L1), package.installedFrom));
    m_available->setText(!package.testing.isEmpty()    ? tr("%1 (testing branch)").arg(package.testing)
                         : package.available.isEmpty() ? orDash({})
                                                       : withOrigin(package.available, package.availableFrom));
    m_available->setToolTip(package.availableFrom == "binary"_L1
                                ? tr("Portage may still build it, for example if your USE flags are different.")
                                : QString());
    m_form->setRowVisible(m_heldBy, package.held);
    m_heldBy->setText(package.heldBy.isEmpty() ? tr("unknown") : package.heldBy.join("\n"_L1));
    m_repository->setText(orDash(package.repository));
    m_homepage->setText(package.homepage.isEmpty() ? orDash({}) : link(package.homepage));
    updateButtons();
}

void DetailsPane::addActions(QMenu *menu)
{
    for (QPushButton *button : {m_install, m_update, m_remove, m_more}) {
        if (button->isHidden()) continue;
        QAction *action = menu->addAction(button->icon(), button->text(), button, &QPushButton::click);
        action->setObjectName(button->objectName() + "Action"_L1);
        action->setEnabled(button->isEnabled());
    }
    menu->addSeparator();
    QAction *copy = menu->addAction(QIcon::fromTheme(u"edit-copy"_s), tr("&Copy name"), this,
                                    [name = m_package.name] { QGuiApplication::clipboard()->setText(name); });
    copy->setObjectName("copyName"_L1);
}

void DetailsPane::setBusy(bool busy)
{
    m_busy = busy;
    updateButtons();
}

void DetailsPane::setChecking(bool checking)
{
    m_checking = checking;
    updateButtons();
}

void DetailsPane::setUpdatable(bool updatable)
{
    m_updatable = updatable;
    updateButtons();
}

void DetailsPane::updateButtons()
{
    const bool installed = !m_package.installed.isEmpty();
    const bool available = !m_package.available.isEmpty();
    m_install->setVisible(!installed);
    const bool testing = !m_package.testing.isEmpty();
    m_install->setEnabled(!m_busy && (available || testing));
    m_install->setText(m_checking ? tr("Checking what it needs…")
                       : testing  ? tr("I&nstall testing version…")
                                  : tr("I&nstall"));
    m_install->setToolTip(testing     ? tr("Shows first what has to be changed for it")
                          : available ? QString()
                                      : tr("No version can be installed now. On Gentoo it may be masked."));
    m_update->setVisible(installed && m_updatable);
    m_update->setEnabled(!m_busy);
    m_remove->setVisible(installed);
    m_remove->setEnabled(!m_busy);
}
