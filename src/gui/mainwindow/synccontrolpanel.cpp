/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "synccontrolpanel.h"
#include "configfile.h"
#include "folder.h"
#include "folderman.h"
#include "mainwindowmetrics.h"
#include "mainwindowutils.h"

#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QProgressBar>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace OCC
{

namespace Metrics = MainWindowMetrics;
using MainWindowUtils::octicon;
using MainWindowUtils::sizeText;
using MainWindowUtils::timeText;

namespace
{

QToolButton *squareButton(QWidget *parent, const QString &icon, const QString &toolTip, int size)
{
    auto *button = new QToolButton(parent);
    button->setIcon(octicon(icon, Metrics::colorText));
    button->setIconSize({Metrics::iconSize, Metrics::iconSize});
    button->setFixedSize(size, size);
    button->setToolTip(toolTip);
    button->setAccessibleName(toolTip);
    button->setAutoRaise(false);
    return button;
}

QString durationText(quint64 ms)
{
    const auto seconds = (ms + 999) / 1000;
    if (seconds < 60) {
        //: %1 is a number of seconds left, for example «40»
        return SyncControlPanel::tr("%1 s").arg(seconds);
    }
    //: %1 is the minutes and %2 the seconds left, for example «3» and «20»
    return SyncControlPanel::tr("%1 min %2 s").arg(seconds / 60).arg(seconds % 60);
}

} // namespace

SyncControlPanel::SyncControlPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Metrics::panelMargin, Metrics::panelMargin, Metrics::panelMargin, Metrics::panelMargin);
    layout->setSpacing(Metrics::panelSpacing);
    layout->addStretch();

    auto *stateBox = new QHBoxLayout;
    stateBox->setSpacing(Metrics::panelSpacing);
    _stateIcon = new QLabel(this);
    _state = new QLabel(this);
    stateBox->addStretch();
    stateBox->addWidget(_stateIcon);
    stateBox->addWidget(_state);
    stateBox->addStretch();
    layout->addLayout(stateBox);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(Metrics::panelSpacing);
    buttons->addStretch();
    _pause = squareButton(this, u"pause"_s, tr("Pause (Ctrl+P)"), Metrics::pauseButtonSize);
    _pause->setIconSize({Metrics::pauseIconSize, Metrics::pauseIconSize});
    _sync = squareButton(this, u"sync"_s, tr("Sync now (F5)"), Metrics::controlButtonSize);
    _pauseFor = squareButton(this, u"clock"_s, tr("Pause for…"), Metrics::controlButtonSize);
    _pauseFor->setPopupMode(QToolButton::InstantPopup);
    _light = squareButton(this, u"zap"_s, tr("Light mode: limits the speed"), Metrics::controlButtonSize);
    _light->setCheckable(true);
    for (auto *button : {_pause, _sync, _pauseFor, _light}) {
        buttons->addWidget(button, 0, Qt::AlignVCenter);
    }
    buttons->addStretch();
    layout->addLayout(buttons);

    _progress = new QProgressBar(this);
    _progress->setTextVisible(false);
    _progress->setFixedHeight(Metrics::barHeight * 2);
    _progress->setRange(0, 100);
    layout->addWidget(_progress);

    _line = new QLabel(this);
    _line->setAlignment(Qt::AlignCenter);
    _line->setTextFormat(Qt::RichText);
    connect(_line, &QLabel::linkActivated, this, &SyncControlPanel::showErrorsRequested);
    layout->addWidget(_line);
    layout->addStretch();

    auto *pauseMenu = new QMenu(_pauseFor);
    const auto addPause = [this, pauseMenu](const QString &text, auto resumeAt) {
        pauseMenu->addAction(text, this, [this, resumeAt] {
            pauseFor(resumeAt());
        });
    };
    addPause(tr("30 minutes"), [] {
        return QDateTime::currentDateTime().addSecs(30 * 60);
    });
    addPause(tr("2 hours"), [] {
        return QDateTime::currentDateTime().addSecs(2 * 60 * 60);
    });
    addPause(tr("8 hours"), [] {
        return QDateTime::currentDateTime().addSecs(8 * 60 * 60);
    });
    addPause(tr("Until tomorrow"), [] {
        return QDateTime(QDate::currentDate().addDays(1), QTime(Metrics::resumeTomorrowHour, 0));
    });
    pauseMenu->addSeparator();
    auto *resumeNow = pauseMenu->addAction(tr("Resume now"), this, [this] {
        setPaused(false);
    });
    connect(pauseMenu, &QMenu::aboutToShow, this, [this, resumeNow] {
        resumeNow->setVisible(isPaused());
    });
    _pauseFor->setMenu(pauseMenu);

    const ConfigFile cfg;
    _light->setChecked(cfg.useDownloadLimit() == 1 && cfg.downloadLimit() == Metrics::lightModeDownloadLimit);

    connect(_pause, &QToolButton::clicked, this, [this] {
        setPaused(!isPaused());
    });
    connect(_sync, &QToolButton::clicked, this, &SyncControlPanel::syncRequested);
    connect(_light, &QToolButton::toggled, this, &SyncControlPanel::setLightMode);

    _resumeTimer.setSingleShot(true);
    connect(&_resumeTimer, &QTimer::timeout, this, [this] {
        setPaused(false);
    });
    _refreshTimer.setInterval(Metrics::refreshInterval);
    connect(&_refreshTimer, &QTimer::timeout, this, &SyncControlPanel::refresh);
    _refreshTimer.start();

    connect(FolderMan::instance(), &FolderMan::folderSyncStateChange, this, &SyncControlPanel::refresh);
    connect(ProgressDispatcher::instance(), &ProgressDispatcher::progressInfo, this, &SyncControlPanel::slotProgress);
    refresh();
}

QList<Folder *> SyncControlPanel::folders() const
{
    return FolderMan::instance()->map().values();
}

SyncResult::Status SyncControlPanel::status() const
{
    return _status;
}

bool SyncControlPanel::isPaused() const
{
    const auto list = folders();
    return !list.isEmpty() && std::all_of(list.cbegin(), list.cend(), [](Folder *folder) {
        return folder->syncPaused();
    });
}

bool SyncControlPanel::isWaitingForProjects() const
{
    const auto list = folders();
    return std::any_of(list.cbegin(), list.cend(), [](Folder *folder) {
        return folder->isWaitingForProjects();
    });
}

void SyncControlPanel::setNoAccount(bool noAccount)
{
    _noAccount = noAccount;
    refresh();
}

void SyncControlPanel::setSignedOut(bool signedOut)
{
    _signedOut = signedOut;
    refresh();
}

void SyncControlPanel::setPaused(bool paused)
{
    if (!paused) {
        _resumeTimer.stop();
        _resumeAt = {};
    }
    for (auto *folder : folders()) {
        folder->setSyncPaused(paused);
    }
    if (!paused) {
        syncNow();
    }
    refresh();
}

void SyncControlPanel::setChoicePending(bool pending)
{
    if (_choicePending != pending) {
        _choicePending = pending;
        refresh();
    }
}

bool SyncControlPanel::isChoicePending() const
{
    return _choicePending;
}

void SyncControlPanel::syncNow()
{
    for (auto *folder : folders()) {
        if (!folder->syncPaused()) {
            FolderMan::instance()->forceSyncForFolder(folder);
        }
    }
}

void SyncControlPanel::pauseFor(const QDateTime &resumeAt)
{
    setPaused(true);
    _resumeAt = resumeAt;
    _resumeTimer.start(std::max<qint64>(0, QDateTime::currentDateTime().msecsTo(resumeAt)));
    refresh();
}

void SyncControlPanel::setLightMode(bool on)
{
    ConfigFile cfg;
    cfg.setUseDownloadLimit(on ? 1 : 0);
    cfg.setUseUploadLimit(on ? 1 : 0);
    if (on) {
        cfg.setDownloadLimit(Metrics::lightModeDownloadLimit);
        cfg.setUploadLimit(Metrics::lightModeUploadLimit);
    }
    FolderMan::instance()->setDirtyNetworkLimits();
    refresh();
}

void SyncControlPanel::slotProgress(const QString &folder, const ProgressInfo &progress)
{
    Q_UNUSED(folder)
    const auto estimates = progress.totalProgress();
    _transfer.totalSize = progress.totalSize();
    _transfer.completedSize = progress.completedSize();
    _transfer.bandwidth = estimates.estimatedBandwidth;
    _transfer.etaMs = estimates.estimatedEta;
    _transfer.active = progress.status() == ProgressInfo::Propagation && progress.totalSize() > progress.completedSize();
    refresh();
}

QString SyncControlPanel::lastSyncText() const
{
    QDateTime last;
    for (auto *folder : folders()) {
        const auto time = folder->syncResult().syncTime();
        if (time.isValid() && (!last.isValid() || time > last)) {
            last = time;
        }
    }
    //: %1 is «today 15:42», «yesterday 09:10» or a date such as «10/12/2026 18:00»
    return last.isValid() ? tr("Last sync: %1").arg(timeText(last)) : QString();
}

void SyncControlPanel::setNotSynced(const QMap<QString, QString> &notSynced)
{
    if (_notSynced != notSynced) {
        _notSynced = notSynced;
        refresh();
    }
}

void SyncControlPanel::setChecking(std::optional<double> percent)
{
    if (_checking != percent) {
        _checking = percent;
        refresh();
    }
}

const QProgressBar *SyncControlPanel::progressBar() const
{
    return _progress;
}

void SyncControlPanel::refresh()
{
    const auto list = folders();
    auto status = SyncResult::Undefined;
    auto conflicts = false;
    ProgressInfo *overall = nullptr;
    FolderMan::trayOverallStatus(list, &status, &conflicts, &overall);
    const auto paused = isPaused();
    const auto waiting = isWaitingForProjects();
    auto errors = 0;
    for (auto *folder : list) {
        errors += folder->syncResult().numErrorItems();
    }

    QString icon;
    QString text;
    QColor color;
    if (_noAccount || _signedOut || list.isEmpty()) {
        icon = u"circle-slash"_s;
        text = _noAccount ? tr("No account") : _signedOut ? tr("Logged out") : tr("No folder yet");
        color = Metrics::colorMuted;
    } else if (waiting) {
        icon = u"clock"_s;
        text = tr("Waiting for the list of projects of the CDE");
        color = Metrics::colorMuted;
    } else if (paused) {
        icon = u"pause"_s;
        text = tr("Paused");
        color = Metrics::colorPaused;
    } else if (status == SyncResult::Error || status == SyncResult::SetupError || status == SyncResult::Problem || errors > 0) {
        icon = u"x-circle-fill"_s;
        text = tr("With errors");
        color = Metrics::colorError;
    } else if (status == SyncResult::SyncRunning || status == SyncResult::SyncPrepare || status == SyncResult::NotYetStarted) {
        icon = u"sync"_s;
        text = _transfer.active ? tr("Syncing") : tr("Checking for changes…");
        color = Metrics::colorSync;
    } else if (!_notSynced.isEmpty()) {
        icon = u"alert"_s;
        text = tr("Up to date");
        color = Metrics::colorBarPaused;
    } else {
        icon = u"check-circle-fill"_s;
        text = tr("Up to date");
        color = Metrics::colorOk;
    }
    _stateIcon->setPixmap(octicon(icon, color).pixmap(Metrics::iconSize, Metrics::iconSize));
    _state->setText(u"<span style=\"color:%1;font-weight:600\">%2</span>"_s.arg(color.name(), text.toHtmlEscaped()));
    _state->setToolTip(FolderMan::trayTooltipStatusString(status, conflicts, paused, overall));

    const auto enabled = !_noAccount && !_signedOut && !list.isEmpty();
    _light->setEnabled(enabled);
    // Nothing to pause, resume or sync until the list of projects has come: the first sync waits for it.
    const auto controls = enabled && !waiting;
    for (auto *button : {_pause, _pauseFor}) {
        button->setEnabled(controls);
    }
    _pause->setIcon(octicon(paused ? u"play"_s : u"pause"_s, controls ? Qt::white : Metrics::colorMuted));
    _pause->setToolTip(paused ? tr("Resume (Ctrl+P)") : tr("Pause (Ctrl+P)"));
    _pause->setAccessibleName(_pause->toolTip());
    _pause->setStyleSheet(controls ? u"QToolButton{background:%1;border:1px solid %1;border-radius:4px}"_s.arg(color.name()) : QString());
    _sync->setEnabled(controls && (!paused || _choicePending));
    _sync->setToolTip(_choicePending ? tr("Apply the checked projects and sync (F5)") : tr("Sync now (F5)"));
    _sync->setAccessibleName(_sync->toolTip());

    const auto transferring = enabled && !paused && _transfer.active;
    const auto searching = status == SyncResult::SyncRunning || status == SyncResult::SyncPrepare || status == SyncResult::NotYetStarted;
    const auto checking = enabled && !paused && !transferring && searching && _checking.has_value();
    _progress->setVisible(transferring || checking);
    if (checking && *_checking < 0.0) {
        _progress->setRange(0, 0); // nothing noted to compare with: it moves without a percentage
    } else {
        _progress->setRange(0, 100);
    }
    if (transferring && _transfer.totalSize > 0) {
        _progress->setValue(int(_transfer.completedSize * 100 / _transfer.totalSize));
    } else if (checking && *_checking >= 0.0) {
        _progress->setValue(int(*_checking));
    }

    QString line;
    if (!enabled) {
        line.clear();
    } else if (paused && _resumeAt.isValid()) {
        //: %1 is «today 21:01» or «tomorrow 08:00»
        line = tr("Resumes %1").arg(timeText(_resumeAt));
    } else if (transferring) {
        //: %1 is the transfer speed, for example «2 MB», and %2 the time left, for example «3 min 20 s»
        line = tr("%1/s · %2 left").arg(sizeText(_transfer.bandwidth), durationText(_transfer.etaMs));
        if (_light->isChecked()) {
            line += u" · "_s + tr("light mode");
        }
    } else if (errors > 0) {
        //: %n is the number of files that could not be synced; keep the link markup as it is
        line = tr("%n file(s) with errors · <a href=\"errors\">Show</a>", "", errors);
    } else if (!_notSynced.isEmpty()) {
        //: %n is the number of files or folders that could not be synced because of their name
        line = tr("%n not synced because of the name", "", int(_notSynced.size()));
    } else {
        line = lastSyncText();
    }
    _line->setText(line.contains(u"<a "_s) ? line : line.toHtmlEscaped());
    QStringList reasons;
    if (enabled && !_notSynced.isEmpty()) {
        reasons.append(tr("Rename them in the CDE to sync them:"));
        for (auto it = _notSynced.cbegin(); it != _notSynced.cend(); ++it) {
            //: One file or folder not synced: %1 is its path, «Project/folder/Name: draft», %2 why, from the sync
            reasons.append(tr("%1 — %2").arg(it.key(), it.value()));
        }
    }
    _line->setToolTip(reasons.join(u'\n'));

    if (_status != status) {
        _status = status;
        Q_EMIT statusChanged();
    }
}

} // namespace OCC
