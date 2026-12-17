/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "filedetailpanel.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QStackedLayout>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::octicon;

FileDetailPanel::FileDetailPanel(QWidget *parent)
    : QWidget(parent)
{
    setFixedWidth(Metrics::projectsDetailWidth);
    _stack = new QStackedLayout(this);

    // Nothing selected
    auto *empty = new QWidget(this);
    auto *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->addStretch(1);
    auto *emptyIcon = new QLabel(empty);
    emptyIcon->setPixmap(MainWindowUtils::fileTypeIcon(QString()).pixmap(Metrics::projectsDetailIconSize, Metrics::projectsDetailIconSize));
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(emptyIcon);
    auto *emptyText = new QLabel(tr("Select a file"), empty);
    emptyText->setAlignment(Qt::AlignCenter);
    emptyText->setStyleSheet(u"color: %1"_s.arg(Metrics::colorMuted.name()));
    emptyLayout->addWidget(emptyText);
    emptyLayout->addStretch(1);
    _stack->addWidget(empty);

    // A file or a folder
    auto *detail = new QWidget(this);
    auto *detailLayout = new QVBoxLayout(detail);
    detailLayout->setContentsMargins(Metrics::panelMargin, Metrics::panelMargin, Metrics::panelMargin, Metrics::panelMargin);
    detailLayout->setSpacing(Metrics::panelSpacing);
    auto *header = new QHBoxLayout;
    _icon = new QLabel(detail);
    header->addWidget(_icon, 0, Qt::AlignTop);
    _name = new QLabel(detail);
    _name->setWordWrap(true);
    auto bold = _name->font();
    bold.setBold(true);
    _name->setFont(bold);
    header->addWidget(_name, 1);
    detailLayout->addLayout(header);

    _show = actionButton(octicon(u"file-directory"_s, Metrics::colorText), tr("Show"));
    _show->setToolTip(tr("Shows it in its folder of this computer, in the File Explorer"));
    detailLayout->addWidget(_show);
    detailLayout->addStretch(1);
    _stack->addWidget(detail);

    connect(_show, &QPushButton::clicked, this, &FileDetailPanel::showRequested);
}

QPushButton *FileDetailPanel::actionButton(const QIcon &icon, const QString &text)
{
    auto *button = new QPushButton(icon, text, this);
    button->setStyleSheet(u"text-align: left; padding: %1px %2px"_s.arg(Metrics::detailButtonPaddingV).arg(Metrics::detailButtonPaddingH));
    return button;
}

void FileDetailPanel::setItem(const Item &item)
{
    _icon->setPixmap(item.icon.pixmap(Metrics::projectsDetailIconSize, Metrics::projectsDetailIconSize));
    _name->setText(item.name);
    _show->setEnabled(item.inFolder);
    _stack->setCurrentIndex(1);
}

void FileDetailPanel::clear()
{
    _stack->setCurrentIndex(0);
}

bool FileDetailPanel::isShowingItem() const
{
    return _stack->currentIndex() == 1;
}

bool FileDetailPanel::canShow() const
{
    return _show->isEnabled();
}

void FileDetailPanel::clickShow()
{
    _show->click();
}

} // namespace OCC
