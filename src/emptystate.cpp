#include "emptystate.h"

#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

EmptyState::EmptyState(const QString &icon, QWidget *parent) : QWidget(parent), m_text(new QLabel)
{
    auto *image = new QLabel;
    image->setAlignment(Qt::AlignCenter);
    image->setPixmap(QIcon::fromTheme(icon).pixmap(QSize(64, 64), devicePixelRatio()));
    m_text->setAlignment(Qt::AlignCenter);
    m_text->setTextFormat(Qt::PlainText);
    m_text->setWordWrap(true);
    m_text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *layout = new QVBoxLayout(this);
    layout->addStretch();
    layout->addWidget(image);
    layout->addSpacing(8);
    layout->addWidget(m_text);
    layout->addStretch();
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    hide();
}

void EmptyState::setText(const QString &text)
{
    m_text->setText(text);
}
