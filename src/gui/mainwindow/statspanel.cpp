/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "statspanel.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"
#include "segmentedbar.h"

#include <QDir>
#include <QGridLayout>
#include <QLabel>
#include <QStorageInfo>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::sizeText;

namespace
{

QString swatch(const QColor &color, const QString &text)
{
    return u"<span style=\"color:%1\">&#9632;</span>&nbsp;%2"_s.arg(color.name(), text.toHtmlEscaped());
}

QString muted(const QString &html)
{
    return u"<span style=\"color:%1\">%2</span>"_s.arg(Metrics::colorMuted.name(), html);
}

} // namespace

StatsPanel::StatsPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Metrics::panelMargin, 0, Metrics::panelMargin, 0);
    layout->setSpacing(0);

    //: %1 is the drive of the user folder, for example «C:»
    _disk = addRow(u"database"_s, tr("Disk %1").arg(QStorageInfo(QDir::homePath()).rootPath().left(2)));
    _downloaded = addRow(u"download"_s, tr("Downloaded files"));
    _projects = addRow(u"file-directory"_s, tr("My projects"));
    layout->addStretch();

    refreshDisk();
    refreshProjects();
}

StatsPanel::Row StatsPanel::addRow(const QString &icon, const QString &title)
{
    auto *rowWidget = new QWidget(this);
    auto *grid = new QGridLayout(rowWidget);
    grid->setContentsMargins(0, Metrics::panelSpacing, 0, Metrics::panelSpacing);
    grid->setHorizontalSpacing(Metrics::panelMargin);
    grid->setVerticalSpacing(Metrics::barGap);

    auto *iconLabel = new QLabel(rowWidget);
    iconLabel->setPixmap(MainWindowUtils::octicon(icon, Metrics::colorMuted).pixmap(Metrics::iconSize, Metrics::iconSize));
    auto *titleLabel = new QLabel(muted(title.toHtmlEscaped()), rowWidget);
    auto *titleBox = new QHBoxLayout;
    titleBox->setSpacing(Metrics::panelSpacing);
    titleBox->addWidget(iconLabel);
    titleBox->addWidget(titleLabel);
    titleBox->addStretch();

    Row row;
    row.reading = new QLabel(rowWidget);
    row.reading->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    row.bar = new SegmentedBar(rowWidget);
    row.bar->setFixedHeight(Metrics::barHeight);
    row.legend = new QLabel(rowWidget);
    auto legendFont = row.legend->font();
    legendFont.setPointSizeF(legendFont.pointSizeF() - 1);
    row.legend->setFont(legendFont);

    grid->addLayout(titleBox, 0, 0);
    grid->addWidget(row.reading, 0, 1);
    grid->addWidget(row.bar, 1, 0, 1, 2);
    grid->addWidget(row.legend, 2, 0, 1, 2);

    qobject_cast<QVBoxLayout *>(layout())->addWidget(rowWidget);
    return row;
}

void StatsPanel::setFolderPath(const QString &path)
{
    _folderPath = path;
    refreshDisk();
}

void StatsPanel::setProjectsSummary(int chosen, int total, qint64 serverBytes, qint64 localBytes)
{
    _chosen = chosen;
    _total = total;
    _serverBytes = serverBytes;
    _localBytes = localBytes;
    _hasSummary = true;
    refreshDisk();
    refreshProjects();
}

void StatsPanel::setSyncState(SyncState state)
{
    _state = state;
    refreshProjects();
}

void StatsPanel::setEmpty(bool empty)
{
    _empty = empty;
    refreshDisk();
    refreshProjects();
}

void StatsPanel::refreshDisk()
{
    const auto storage = QStorageInfo(_folderPath.isEmpty() || !QDir(_folderPath).exists() ? QDir::homePath() : _folderPath);
    const auto total = double(storage.bytesTotal());
    const auto free = double(storage.bytesAvailable());
    const auto cm = _empty ? 0.0 : double(_localBytes);
    const auto others = std::max(0.0, total - free - cm);
    const auto almostFull = total > 0 && free / total < Metrics::diskAlmostFullRatio;

    _disk.reading->setText(tr("<b style=\"color:%1\">%2</b> free of %3", "%2 free bytes, %3 disk size, e.g. 158 GB free of 477 GB")
                               .arg((almostFull ? Metrics::colorError : Metrics::colorText).name(), sizeText(qint64(free)), sizeText(qint64(total))));
    //: %1 is the size the synced folder takes on the disk, for example «12,4 GB»
    _disk.bar->setSegments({{cm, Metrics::colorCm, tr("CM Desktop Connector: %1").arg(sizeText(qint64(cm)))},
                            //: %1 is the size the other programs take on the disk, for example «180 GB»
                            {others, almostFull ? Metrics::colorFull : Metrics::colorOther, tr("Other programs: %1").arg(sizeText(qint64(others)))}},
                           total);
    _disk.legend->setText(almostFull ? u"<span style=\"color:%1\">%2</span>"_s.arg(Metrics::colorError.name(), tr("Little space left").toHtmlEscaped())
                                     //: %1 is the size the synced folder takes on the disk, for example «12,4 GB»
                                     : muted(swatch(Metrics::colorCm, tr("CM Desktop Connector %1").arg(sizeText(qint64(cm)))) + u"&nbsp;&nbsp;"_s
                                             + swatch(Metrics::colorOther, tr("other programs")) + u"&nbsp;&nbsp;"_s + swatch(Metrics::colorFree, tr("free"))));
}

void StatsPanel::refreshProjects()
{
    if (_empty || !_hasSummary) {
        for (const auto &row : {_downloaded, _projects}) {
            row.reading->setText(muted(u"—"_s));
            row.bar->setSegments({}, 0);
            row.legend->clear();
        }
        return;
    }

    //: %1 is the size downloaded to this computer and %2 the size of the chosen projects in the CDE, for example «3,2 GB» and «8 GB»
    _downloaded.reading->setText(tr("<b>%1</b> of %2", "%1 downloaded bytes of %2 bytes in the CDE").arg(sizeText(_localBytes), sizeText(_serverBytes)));
    const auto cloudOnly = std::max<qint64>(0, _serverBytes - _localBytes);
    //: %1 is a size, for example «3,2 GB»
    _downloaded.bar->setSegments({{double(_localBytes), Metrics::colorCm, tr("On this computer: %1").arg(sizeText(_localBytes))},
                                  //: %1 is a size, for example «4,8 GB»
                                  {double(cloudOnly), Metrics::colorOther, tr("Only in the cloud: %1").arg(sizeText(cloudOnly))}},
                                 double(std::max<qint64>(_serverBytes, _localBytes)));
    //: %1 is a size, for example «3,2 GB»
    _downloaded.legend->setText(muted(swatch(Metrics::colorCm, tr("on this computer %1").arg(sizeText(_localBytes)))
                                      + u"&nbsp;&nbsp;"_s
                                      //: %1 is a size, for example «4,8 GB»
                                      + swatch(Metrics::colorOther, tr("only in the cloud %1").arg(sizeText(cloudOnly)))));

    //: %1 is the number of projects chosen for this computer and %2 the number of projects of the account in the CDE, for example «3» and «12»
    _projects.reading->setText(tr("<b>%1</b> of %2", "%1 chosen projects of %2 projects in the CDE").arg(_chosen).arg(_total));
    QColor color;
    QString state;
    switch (_state) {
    case SyncState::Ok:
        color = Metrics::colorOk;
        state = tr("up to date");
        break;
    case SyncState::Syncing:
        color = Metrics::colorSync;
        state = tr("syncing");
        break;
    case SyncState::Error:
        color = Metrics::colorError;
        state = tr("with errors");
        break;
    case SyncState::Paused:
        color = Metrics::colorPaused;
        state = tr("paused");
        break;
    }
    _projects.bar->setSegments({{double(_chosen), color, u"%1 %2"_s.arg(_chosen).arg(state)}}, double(_chosen));
    _projects.legend->setText(_chosen ? muted(swatch(color, u"%1 %2"_s.arg(_chosen).arg(state))) : QString());
}

} // namespace OCC
