/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "projectssettings.h"

#include "account.h"
#include "accountmanager.h"
#include "accountstate.h"
#include "common/pinstate.h"
#include "common/utility.h"
#include "common/vfs.h"
#include "folder.h"
#include "folderman.h"
#include "networkjobs.h"

#include <QApplication>
#include <QBuffer>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QLoggingCategory>
#include <QMessageBox>
#include <QNetworkReply>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <thread>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace OCC
{

Q_LOGGING_CATEGORY(lcProjectsSettings, "nextcloud.gui.projectssettings", QtInfoMsg)

namespace
{
enum Column {
    NameColumn = 0,
    ServerSizeColumn,
    LocalSizeColumn,
    AvailableColumn,
    StateColumn,
    ColumnCount,
};
constexpr int IdRole = Qt::UserRole + 1;
constexpr int PageRoots = 15; // main projects per page
constexpr int ConfirmAbove = 15; // «Select all» / «Clear all» ask first above this many
constexpr int QueueBatch = 20; // projects per step of the queue
constexpr int QueueIntervalMs = 15;
const auto projectsPath = QStringLiteral("cmdc/proyectos");
}

ProjectsSettings::ProjectsSettings(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *title = new QLabel(tr("Projects"), this);
    auto titleFont = title->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.3);
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    _summary = new QLabel(this);
    _summary->setWordWrap(true);
    layout->addWidget(_summary);

    auto *bar = new QHBoxLayout;
    _search = new QLineEdit(this);
    _search->setPlaceholderText(tr("Search a project…"));
    _search->setClearButtonEnabled(true);
    connect(_search, &QLineEdit::textChanged, this, &ProjectsSettings::slotFilter);
    bar->addWidget(_search, 1);
    _selectAll = new QPushButton(tr("Select all"), this);
    connect(_selectAll, &QPushButton::clicked, this, [this] {
        slotSelectAll(true);
    });
    bar->addWidget(_selectAll);
    _selectNone = new QPushButton(tr("Clear all"), this);
    connect(_selectNone, &QPushButton::clicked, this, [this] {
        slotSelectAll(false);
    });
    bar->addWidget(_selectNone);
    layout->addLayout(bar);

    // The list scrolls inside the window: the window keeps its size however many projects there are (UI-68).
    _tree = new QTreeWidget(this);
    _tree->setColumnCount(ColumnCount);
    _tree->setHeaderLabels({tr("Project"), tr("In the CDE"), tr("On this computer"), tr("Available"), tr("State")});
    _tree->setRootIsDecorated(true);
    _tree->setUniformRowHeights(true);
    _tree->setAlternatingRowColors(true);
    _tree->setSelectionMode(QAbstractItemView::NoSelection);
    _tree->header()->setStretchLastSection(false);
    _tree->header()->setSectionResizeMode(NameColumn, QHeaderView::Stretch);
    for (const auto column : {ServerSizeColumn, LocalSizeColumn, AvailableColumn, StateColumn}) {
        _tree->header()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    }
    _tree->headerItem()->setTextAlignment(ServerSizeColumn, Qt::AlignRight | Qt::AlignVCenter);
    _tree->headerItem()->setTextAlignment(LocalSizeColumn, Qt::AlignRight | Qt::AlignVCenter);
    connect(_tree, &QTreeWidget::itemChanged, this, &ProjectsSettings::slotItemChanged);
    layout->addWidget(_tree, 1);

    _more = new QPushButton(this);
    _more->setFlat(true);
    _more->hide();
    connect(_more, &QPushButton::clicked, this, &ProjectsSettings::slotShowMore);
    layout->addWidget(_more);

    _message = new QLabel(this);
    _message->setWordWrap(true);
    _message->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(_message);

    auto *footer = new QHBoxLayout;
    auto *openFolder = new QPushButton(tr("Open folder"), this);
    connect(openFolder, &QPushButton::clicked, this, &ProjectsSettings::slotOpenFolder);
    footer->addWidget(openFolder);
    footer->addStretch(1);
    _undo = new QPushButton(tr("Undo"), this);
    connect(_undo, &QPushButton::clicked, this, &ProjectsSettings::slotUndo);
    footer->addWidget(_undo);
    _save = new QPushButton(tr("Save"), this);
    _save->setDefault(true);
    connect(_save, &QPushButton::clicked, this, &ProjectsSettings::slotSave);
    footer->addWidget(_save);
    layout->addLayout(footer);

    // The queue's progress, over the list (the list is not usable meanwhile).
    _overlay = new QFrame(this);
    _overlay->setObjectName(QStringLiteral("projectsQueueOverlay"));
    _overlay->setAutoFillBackground(true);
    auto overlayPalette = _overlay->palette();
    auto overlayColor = overlayPalette.color(QPalette::Base);
    overlayColor.setAlpha(235);
    overlayPalette.setColor(QPalette::Window, overlayColor);
    _overlay->setPalette(overlayPalette);
    auto *overlayLayout = new QVBoxLayout(_overlay);
    overlayLayout->addStretch(1);
    auto *overlayBox = new QWidget(_overlay);
    overlayBox->setMaximumWidth(360);
    auto *boxLayout = new QVBoxLayout(overlayBox);
    _overlayLabel = new QLabel(overlayBox);
    _overlayLabel->setAlignment(Qt::AlignCenter);
    auto boldFont = _overlayLabel->font();
    boldFont.setBold(true);
    _overlayLabel->setFont(boldFont);
    boxLayout->addWidget(_overlayLabel);
    _overlayBar = new QProgressBar(overlayBox);
    _overlayBar->setTextVisible(false);
    boxLayout->addWidget(_overlayBar);
    auto *overlayHint = new QLabel(tr("In batches: the window keeps responding."), overlayBox);
    overlayHint->setAlignment(Qt::AlignCenter);
    boxLayout->addWidget(overlayHint);
    auto *cancel = new QPushButton(tr("Cancel"), overlayBox);
    connect(cancel, &QPushButton::clicked, this, &ProjectsSettings::slotCancelQueue);
    boxLayout->addWidget(cancel, 0, Qt::AlignHCenter);
    overlayLayout->addWidget(overlayBox, 0, Qt::AlignHCenter);
    overlayLayout->addStretch(1);
    _overlay->hide();

    _queueTimer.setInterval(QueueIntervalMs);
    connect(&_queueTimer, &QTimer::timeout, this, &ProjectsSettings::slotQueueStep);

    connect(AccountManager::instance(), &AccountManager::accountAdded, this, [this] {
        if (isVisible()) {
            reload();
        } else {
            _loaded = false;
        }
    });

    refreshSummary();
}

void ProjectsSettings::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!_loaded) {
        reload();
    } else {
        computeLocalSizes();
    }
}

void ProjectsSettings::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    placeOverlay();
}

void ProjectsSettings::placeOverlay()
{
    _overlay->setGeometry(_tree->geometry());
    _overlay->raise();
}

AccountState *ProjectsSettings::currentAccount() const
{
    // The account of the first sync folder, else the first account.
    const auto folders = FolderMan::instance()->map();
    for (auto *folder : folders) {
        if (folder && folder->accountState()) {
            return folder->accountState();
        }
    }
    const auto accounts = AccountManager::instance()->accounts();
    return accounts.isEmpty() ? nullptr : accounts.first().data();
}

Folder *ProjectsSettings::folderFor(AccountState *accountState) const
{
    const auto folders = FolderMan::instance()->map();
    for (auto *folder : folders) {
        if (folder && folder->accountState() == accountState && folder->remotePath() == QStringLiteral("/")) {
            return folder;
        }
    }
    for (auto *folder : folders) {
        if (folder && folder->accountState() == accountState) {
            return folder;
        }
    }
    return nullptr;
}

const ProjectsSettings::Project *ProjectsSettings::project(qint64 id) const
{
    const auto it = _index.constFind(id);
    return it == _index.cend() ? nullptr : &_projects.at(it.value());
}

QList<qint64> ProjectsSettings::descendants(qint64 id) const
{
    QList<qint64> result;
    QList<qint64> pending = _children.value(id);
    while (!pending.isEmpty()) {
        const auto child = pending.takeFirst();
        result.append(child);
        pending.append(_children.value(child));
    }
    return result;
}

void ProjectsSettings::reload()
{
    _accountState = currentAccount();
    if (!_accountState) {
        setProjects({});
        setBusy(false, tr("Connect an account first."));
        return;
    }
    _loaded = true;
    setBusy(true, tr("Loading the projects from the CDE…"));
    const auto account = _accountState->account();
    QNetworkRequest request;
    request.setRawHeader("Accept", "application/json");
    auto *job = account->sendRequest(QByteArrayLiteral("GET"), Utility::concatUrlPath(account->url(), projectsPath), request);
    connect(job, &SimpleNetworkJob::finishedSignal, this, [this](QNetworkReply *reply) {
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto json = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError || status != 200 || !json.contains(QStringLiteral("proyectos"))) {
            qCWarning(lcProjectsSettings) << "Could not load the projects" << status << reply->errorString();
            setBusy(false,
                    tr("Could not load the projects from the CDE (%1). Try again later.").arg(status > 0 ? QString::number(status) : reply->errorString()));
            _loaded = false;
            return;
        }
        setProjects(json.value(QStringLiteral("proyectos")).toArray());
        setBusy(false);
    });
}

QString ProjectsSettings::folderNameFor(const QString &name, const QString &identifier)
{
    // As the gateway names them (Escritorio::Listado#nombre_de): what Windows does not allow becomes «-».
    static const QRegularExpression notInWindows(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1f]"));
    static const QRegularExpression trailing(QStringLiteral("[. ]+$"));
    auto folderName = name.normalized(QString::NormalizationForm_C);
    folderName.replace(notInWindows, QStringLiteral("-"));
    folderName = folderName.trimmed();
    folderName.remove(trailing);
    return folderName.isEmpty() ? identifier : folderName;
}

void ProjectsSettings::setProjects(const QJsonArray &projects)
{
    _projects.clear();
    _index.clear();
    _children.clear();
    _savedIds.clear();
    QHash<QString, int> nameCount;
    for (const auto &value : projects) {
        const auto object = value.toObject();
        Project p;
        p.id = object.value(QStringLiteral("id")).toInteger();
        p.parentId = object.value(QStringLiteral("padre")).toInteger();
        p.name = object.value(QStringLiteral("nombre")).toString();
        p.identifier = object.value(QStringLiteral("identificador")).toString();
        p.folderName = object.value(QStringLiteral("carpeta")).toString();
        p.bytes = object.contains(QStringLiteral("bytes")) ? object.value(QStringLiteral("bytes")).toInteger(-1) : -1;
        if (object.value(QStringLiteral("elegido")).toBool()) {
            _savedIds.insert(p.id);
            nameCount[folderNameFor(p.name, p.identifier)]++;
        }
        _index.insert(p.id, static_cast<int>(_projects.size()));
        _projects.append(p);
    }
    for (auto &p : _projects) {
        // Without «carpeta» (an older gateway), the same name the gateway gives: two with the same name get their identifier.
        if (p.folderName.isEmpty()) {
            const auto base = folderNameFor(p.name, p.identifier);
            p.folderName = nameCount.value(base) > 1 ? QStringLiteral("%1 (%2)").arg(base, p.identifier) : base;
        }
        if (p.parentId && _index.contains(p.parentId)) {
            _children[p.parentId].append(p.id);
        }
    }
    _chosen = _savedIds;
    _pageRoots = PageRoots;
    fillTree();
    computeLocalSizes();
}

QList<qint64> ProjectsSettings::filteredIds() const
{
    const auto needle = _search->text().trimmed();
    QList<qint64> ids;
    for (const auto &p : _projects) {
        if (needle.isEmpty() || p.name.contains(needle, Qt::CaseInsensitive)) {
            ids.append(p.id);
        }
    }
    return ids;
}

void ProjectsSettings::fillTree()
{
    const QSignalBlocker blocker(_tree);
    _filling = true;
    _tree->clear();
    _items.clear();

    // What is shown: everything, or the matches with their parents as context.
    const auto needle = _search->text().trimmed();
    QSet<qint64> visible;
    for (const auto &p : std::as_const(_projects)) {
        if (needle.isEmpty() || p.name.contains(needle, Qt::CaseInsensitive)) {
            for (auto id = p.id; id && _index.contains(id) && !visible.contains(id); id = project(id)->parentId) {
                visible.insert(id);
            }
        }
    }
    // The main projects (no visible parent), 15 per page; each one with its whole visible tree.
    QList<qint64> roots;
    for (const auto &p : std::as_const(_projects)) {
        if (visible.contains(p.id) && !visible.contains(p.parentId)) {
            roots.append(p.id);
        }
    }
    std::function<void(qint64, QTreeWidgetItem *)> add = [&](qint64 id, QTreeWidgetItem *parentItem) {
        const auto *p = project(id);
        auto *item = parentItem ? new QTreeWidgetItem(parentItem) : new QTreeWidgetItem(_tree);
        item->setData(NameColumn, IdRole, id);
        item->setText(NameColumn, p->name);
        item->setToolTip(NameColumn, p->name);
        item->setFlags((item->flags() | Qt::ItemIsUserCheckable) & ~Qt::ItemIsSelectable);
        item->setTextAlignment(ServerSizeColumn, Qt::AlignRight | Qt::AlignVCenter);
        item->setTextAlignment(LocalSizeColumn, Qt::AlignRight | Qt::AlignVCenter);
        _items.insert(id, item);
        for (const auto child : _children.value(id)) {
            if (visible.contains(child)) {
                add(child, item);
            }
        }
    };
    const auto shown = std::min<qsizetype>(roots.size(), _pageRoots);
    for (qsizetype i = 0; i < shown; ++i) {
        add(roots.at(i), nullptr);
    }
    _tree->expandAll();
    refreshChecks();
    _filling = false;

    const auto left = roots.size() - shown;
    _more->setVisible(left > 0);
    _more->setText(tr("Show %1 more · %2 left").arg(std::min<qsizetype>(PageRoots, left)).arg(left));
    _selectAll->setText(tr("Select all (%1)").arg(filteredIds().size()));
    refreshSummary();
}

void ProjectsSettings::slotShowMore()
{
    _pageRoots += PageRoots;
    fillTree();
}

QString ProjectsSettings::sizeText(qint64 bytes)
{
    return bytes < 0 ? QStringLiteral("—") : QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

void ProjectsSettings::refreshChecks()
{
    const QSignalBlocker blocker(_tree);
    for (auto it = _items.cbegin(); it != _items.cend(); ++it) {
        const auto own = _chosen.contains(it.key());
        const auto below = descendants(it.key());
        const auto mixed = std::any_of(below.cbegin(), below.cend(), [this, own](qint64 d) {
            return _chosen.contains(d) != own;
        });
        it.value()->setCheckState(NameColumn, mixed ? Qt::PartiallyChecked : own ? Qt::Checked : Qt::Unchecked);
        refreshRow(it.value());
    }
}

void ProjectsSettings::refreshRow(QTreeWidgetItem *item)
{
    const auto id = item->data(NameColumn, IdRole).toLongLong();
    const auto *p = project(id);
    if (!p) {
        return;
    }
    const auto checked = _chosen.contains(id);
    const auto saved = _savedIds.contains(id);

    // The parent's own size and, when it has children, with them: what checking it brings.
    auto sizes = sizeText(p->bytes);
    const auto below = descendants(id);
    if (!below.isEmpty() && p->bytes >= 0) {
        auto total = p->bytes;
        for (const auto d : below) {
            total += std::max<qint64>(0, project(d)->bytes);
        }
        sizes = tr("%1 (%2 with children)").arg(sizeText(p->bytes), sizeText(total));
    }
    item->setText(ServerSizeColumn, sizes);

    QString state;
    if (checked && !saved) {
        state = tr("Added when saved");
    } else if (!checked && saved) {
        state = tr("Removed when saved");
    } else if (checked) {
        state = tr("On this computer");
    } else {
        state = tr("Not on this computer");
    }
    item->setText(StateColumn, state);
    item->setText(LocalSizeColumn, checked && saved && _localBytes.contains(p->folderName) ? sizeText(_localBytes.value(p->folderName)) : QStringLiteral("—"));

    // «Available» only for a project already in the folder (saved): pinning works on its local folder.
    auto *folder = _accountState ? folderFor(_accountState) : nullptr;
    if (checked && saved && folder && folder->virtualFilesEnabled()) {
        auto *combo = qobject_cast<QComboBox *>(_tree->itemWidget(item, AvailableColumn));
        if (!combo) {
            combo = new QComboBox(_tree);
            combo->addItem(tr("When opened"));
            combo->addItem(tr("Always"));
            combo->setToolTip(tr("«When opened» downloads each file when you open it. «Always» keeps the whole project on this computer to work offline."));
            const auto pin = folder->vfs().pinState(p->folderName);
            combo->setCurrentIndex(pin && *pin == PinState::AlwaysLocal ? 1 : 0);
            connect(combo, &QComboBox::currentIndexChanged, this, [this, id](int index) {
                setAvailability(id, index == 1);
            });
            _tree->setItemWidget(item, AvailableColumn, combo);
        }
    } else if (_tree->itemWidget(item, AvailableColumn)) {
        _tree->removeItemWidget(item, AvailableColumn);
    }
}

void ProjectsSettings::refreshSummary()
{
    qint64 serverBytes = 0;
    bool serverKnown = false;
    qint64 localBytes = 0;
    for (const auto &p : std::as_const(_projects)) {
        if (!_chosen.contains(p.id)) {
            continue;
        }
        if (p.bytes >= 0) {
            serverBytes += p.bytes;
            serverKnown = true;
        }
        localBytes += _localBytes.value(p.folderName);
    }
    auto text = tr("%1 of %2 on this computer").arg(_chosen.size()).arg(_projects.size());
    if (serverKnown) {
        text += tr(" · %1 in the CDE").arg(sizeText(serverBytes));
    }
    text += tr(" · %1 downloaded").arg(sizeText(localBytes));
    _summary->setText(text);

    const auto queueRunning = _queueTimer.isActive();
    const auto changed = _chosen != _savedIds;
    _undo->setEnabled(changed && !queueRunning);
    _save->setEnabled(changed && _accountState && !queueRunning);
}

void ProjectsSettings::slotItemChanged(QTreeWidgetItem *item, int column)
{
    if (_filling || column != NameColumn || _queueTimer.isActive()) {
        return;
    }
    // A click on a project checks or unchecks it with its children and grandchildren.
    const auto id = item->data(NameColumn, IdRole).toLongLong();
    const auto add = !_chosen.contains(id);
    const auto group = QList<qint64>{id} + descendants(id);
    for (const auto g : group) {
        if (add) {
            _chosen.insert(g);
        } else {
            _chosen.remove(g);
        }
    }
    _message->clear();
    refreshChecks();
    refreshSummary();
}

void ProjectsSettings::slotFilter(const QString &)
{
    _pageRoots = PageRoots;
    fillTree();
}

void ProjectsSettings::slotSelectAll(bool select)
{
    if (_queueTimer.isActive()) {
        return;
    }
    const auto ids = filteredIds();
    if (ids.isEmpty()) {
        return;
    }
    if (ids.size() > ConfirmAbove) {
        const auto question = select
            ? tr("Check the %1 projects of the list? They will all appear in your folder (they take no space until you open them).").arg(ids.size())
            : tr("Uncheck the %1 projects of the list? They disappear from your folder (they stay in the CDE).").arg(ids.size());
        if (QMessageBox::question(this, select ? tr("Select all") : tr("Clear all"), question) != QMessageBox::Yes) {
            return;
        }
    }
    _queue = ids;
    _queueDone = 0;
    _queueAdd = select;
    _overlayBar->setRange(0, static_cast<int>(_queue.size()));
    _overlayBar->setValue(0);
    _overlayLabel->setText((select ? tr("Checking %1 of %2…") : tr("Unchecking %1 of %2…")).arg(0).arg(_queue.size()));
    _message->clear();
    _tree->setEnabled(false);
    _search->setEnabled(false);
    _selectAll->setEnabled(false);
    _selectNone->setEnabled(false);
    placeOverlay();
    _overlay->show();
    _queueTimer.start();
    refreshSummary();
}

void ProjectsSettings::slotQueueStep()
{
    const auto end = std::min<qsizetype>(_queueDone + QueueBatch, _queue.size());
    for (auto i = _queueDone; i < end; ++i) {
        if (_queueAdd) {
            _chosen.insert(_queue.at(i));
        } else {
            _chosen.remove(_queue.at(i));
        }
    }
    _queueDone = static_cast<int>(end);
    _overlayBar->setValue(_queueDone);
    _overlayLabel->setText((_queueAdd ? tr("Checking %1 of %2…") : tr("Unchecking %1 of %2…")).arg(_queueDone).arg(_queue.size()));
    if (_queueDone < _queue.size()) {
        return;
    }
    _queueTimer.stop();
    _overlay->hide();
    _tree->setEnabled(true);
    _search->setEnabled(true);
    _selectAll->setEnabled(true);
    _selectNone->setEnabled(true);
    refreshChecks();
    refreshSummary();
    _message->setText((_queueAdd ? tr("%1 projects checked.") : tr("%1 projects unchecked.")).arg(_queue.size()) + QLatin1Char(' ')
                      + tr("«Save» keeps the choice."));
}

void ProjectsSettings::slotCancelQueue()
{
    _queueTimer.stop();
    _overlay->hide();
    _tree->setEnabled(true);
    _search->setEnabled(true);
    _selectAll->setEnabled(true);
    _selectNone->setEnabled(true);
    refreshChecks();
    refreshSummary();
    _message->setText(tr("Stopped: what was already done stays. «Undo» puts everything back as it was."));
}

void ProjectsSettings::slotUndo()
{
    _chosen = _savedIds;
    refreshChecks();
    refreshSummary();
    _message->clear();
}

void ProjectsSettings::slotSave()
{
    if (!_accountState) {
        return;
    }
    QJsonArray ids;
    for (const auto id : std::as_const(_chosen)) {
        ids.append(id);
    }
    const auto count = _chosen.size();
    const auto body = QJsonDocument(QJsonObject{{QStringLiteral("ids"), ids}}).toJson(QJsonDocument::Compact);
    auto *buffer = new QBuffer(this);
    buffer->setData(body);
    buffer->open(QIODevice::ReadOnly);

    QNetworkRequest request;
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    const auto account = _accountState->account();
    setBusy(true, tr("Saving…"));
    auto *job = account->sendRequest(QByteArrayLiteral("POST"), Utility::concatUrlPath(account->url(), projectsPath), request, buffer);
    buffer->setParent(job);
    connect(job, &SimpleNetworkJob::finishedSignal, this, [this, count](QNetworkReply *reply) {
        const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto json = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError || status != 200 || !json.contains(QStringLiteral("proyectos"))) {
            qCWarning(lcProjectsSettings) << "Could not save the projects" << status << reply->errorString();
            setBusy(false, tr("Could not save the choice (%1). Nothing changed.").arg(status > 0 ? QString::number(status) : reply->errorString()));
            return;
        }
        const auto page = _pageRoots;
        setProjects(json.value(QStringLiteral("proyectos")).toArray());
        _pageRoots = page;
        fillTree();
        setBusy(
            false,
            tr("Saved: %n project(s) in your folder. The choice is kept in your CDE account; the folder changes in about 30 s.", "", static_cast<int>(count)));
        if (auto *folder = folderFor(_accountState)) {
            folder->scheduleThisFolderSoon();
        }
    });
}

void ProjectsSettings::setAvailability(qint64 projectId, bool always)
{
    auto *folder = _accountState ? folderFor(_accountState) : nullptr;
    const auto *p = project(projectId);
    if (!folder || !p) {
        return;
    }
    // «Always»: pinned, everything is downloaded and kept; «When opened»: back to the folder's default (on demand).
    if (!folder->vfs().setPinState(p->folderName, always ? PinState::AlwaysLocal : PinState::Unspecified)) {
        _message->setText(tr("Could not change «%1».").arg(p->name));
        return;
    }
    folder->scheduleThisFolderSoon();
    _message->setText(always ? tr("«%1» is being downloaded to keep it on this computer.").arg(p->name)
                             : tr("«%1»: each file is downloaded when you open it.").arg(p->name));
}

void ProjectsSettings::slotOpenFolder()
{
    if (auto *folder = _accountState ? folderFor(_accountState) : nullptr) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(folder->path()));
    }
}

void ProjectsSettings::setBusy(bool busy, const QString &message)
{
    _tree->setEnabled(!busy);
    _search->setEnabled(!busy);
    _selectAll->setEnabled(!busy);
    _selectNone->setEnabled(!busy);
    _message->setText(message);
    if (busy) {
        _save->setEnabled(false);
        _undo->setEnabled(false);
    } else {
        refreshSummary();
    }
}

void ProjectsSettings::localSizes(QObject *context, const QString &root, const QStringList &names, std::function<void(const QHash<QString, qint64> &)> done)
{
    QPointer<QObject> guard(context);
    std::thread([guard, root, names, done = std::move(done)] {
        QHash<QString, qint64> sizes;
        for (const auto &name : names) {
            qint64 total = 0;
            QDirIterator it(name.isEmpty() ? root : QDir(root).filePath(name), QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                it.next();
                const auto info = it.fileInfo();
                if (info.fileName().startsWith(QStringLiteral(".sync_"))) {
                    continue;
                }
#ifdef Q_OS_WIN
                // Placeholders of virtual files (not downloaded yet) take no space.
                const auto attributes = GetFileAttributesW(reinterpret_cast<const wchar_t *>(QDir::toNativeSeparators(info.absoluteFilePath()).utf16()));
                if (attributes != INVALID_FILE_ATTRIBUTES
                    && (attributes & (FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS | FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_OPEN))) {
                    continue;
                }
#endif
                total += info.size();
            }
            sizes.insert(name, total);
        }
        QMetaObject::invokeMethod(
            qApp,
            [guard, sizes, done] {
                if (guard) {
                    done(sizes);
                }
            },
            Qt::QueuedConnection);
    }).detach();
}

void ProjectsSettings::computeLocalSizes()
{
    auto *folder = _accountState ? folderFor(_accountState) : nullptr;
    if (!folder) {
        return;
    }
    QStringList names;
    for (const auto &p : std::as_const(_projects)) {
        if (_savedIds.contains(p.id)) {
            names.append(p.folderName);
        }
    }
    localSizes(this, folder->path(), names, [this](const QHash<QString, qint64> &sizes) {
        _localBytes = sizes;
        refreshChecks();
        refreshSummary();
    });
}

} // namespace OCC
