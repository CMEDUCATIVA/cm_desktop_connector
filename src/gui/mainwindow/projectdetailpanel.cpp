/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectdetailpanel.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "projectsmodel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedLayout>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::octicon;

ProjectDetailPanel::ProjectDetailPanel(QWidget *parent)
    : QWidget(parent)
{
    setFixedWidth(Metrics::projectsDetailWidth);
    _stack = new QStackedLayout(this);

    // Nothing selected
    auto *empty = new QWidget(this);
    auto *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->addStretch(1);
    auto *emptyIcon = new QLabel(empty);
    emptyIcon->setPixmap(octicon(u"file-directory"_s, Metrics::colorMuted, Metrics::projectsDetailIconSize)
                             .pixmap(Metrics::projectsDetailIconSize, Metrics::projectsDetailIconSize));
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(emptyIcon);
    auto *emptyText = new QLabel(tr("Select a project"), empty);
    emptyText->setAlignment(Qt::AlignCenter);
    emptyText->setStyleSheet(u"color: %1"_s.arg(Metrics::colorMuted.name()));
    emptyLayout->addWidget(emptyText);
    emptyLayout->addStretch(1);
    _stack->addWidget(empty);

    // A project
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

    _show = new QPushButton(octicon(u"file-directory"_s, Metrics::colorText), tr("Show"), detail);
    _show->setStyleSheet(u"text-align: left; padding: %1px %2px"_s.arg(Metrics::detailButtonPaddingV).arg(Metrics::detailButtonPaddingH));
    detailLayout->addWidget(_show);
    detailLayout->addStretch(1);
    _stack->addWidget(detail);

    connect(_show, &QPushButton::clicked, this, [this] {
        Q_EMIT showRequested(_id);
    });
}

void ProjectDetailPanel::setProject(const ProjectsModel *model, qint64 id)
{
    const auto *p = model ? model->project(id) : nullptr;
    _id = p ? id : 0;
    if (!p) {
        _stack->setCurrentIndex(0);
        return;
    }
    const auto inFolder = model->isChosen(id) && model->isSaved(id);
    _icon->setPixmap(octicon(u"file-directory-fill"_s, inFolder ? Metrics::colorFolder : Metrics::colorFolderOff, Metrics::projectsDetailIconSize)
                         .pixmap(Metrics::projectsDetailIconSize, Metrics::projectsDetailIconSize));
    //: %1 is the outline number of the project, for example «2.1»; %2 its name
    _name->setText(tr("%1 · %2").arg(model->number(id), p->name));
    _show->setEnabled(inFolder);
    _stack->setCurrentIndex(1);
}

qint64 ProjectDetailPanel::projectId() const
{
    return _id;
}

bool ProjectDetailPanel::canShow() const
{
    return _stack->currentIndex() == 1 && _show->isEnabled();
}

void ProjectDetailPanel::clickShow()
{
    _show->click();
}

} // namespace OCC
