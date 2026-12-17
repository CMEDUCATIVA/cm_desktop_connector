/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "mainwindowutils.h"
#include "configfile.h"
#include "mainwindowmetrics.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSvgRenderer>
#include <QTimer>
#include <QVBoxLayout>

#include <thread>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

using namespace Qt::StringLiterals;

namespace OCC::MainWindowUtils
{

namespace Metrics = MainWindowMetrics;

QIcon octicon(const QString &name, const QColor &color, int size)
{
    QSvgRenderer renderer(u":/cmdc/octicons/%1.svg"_s.arg(name));
    QIcon icon;
    // Two densities, so the icon stays sharp on scaled screens.
    for (const auto scale : {1, 2}) {
        QPixmap pixmap(size * scale, size * scale);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(pixmap.rect(), color);
        painter.end();
        pixmap.setDevicePixelRatio(scale);
        icon.addPixmap(pixmap);
    }
    return icon;
}

QIcon withBadge(const QIcon &base, const QString &badge, const QColor &color)
{
    if (badge.isEmpty()) {
        return base;
    }
    QIcon icon;
    const auto size = Metrics::iconSize;
    const auto badgeSize = Metrics::folderBadgeSize;
    for (const auto scale : {1, 2}) {
        auto pixmap = base.pixmap(QSize(size, size), scale);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF place(size - badgeSize, size - badgeSize, badgeSize, badgeSize);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        painter.drawEllipse(place);
        painter.drawPixmap(place.adjusted(1, 1, -1, -1).toRect(), octicon(badge, color, badgeSize).pixmap(QSize(badgeSize, badgeSize), scale));
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

QString nearestExisting(const QString &root, const QString &relativePath)
{
    auto path = relativePath;
    while (!path.isEmpty() && !QFileInfo::exists(QDir(root).filePath(path))) {
        path = path.contains(u'/') ? path.section(u'/', 0, -2) : QString();
    }
    return path.isEmpty() ? QDir::cleanPath(root) : QDir::cleanPath(QDir(root).filePath(path));
}

QIcon fileTypeIcon(const QString &suffix)
{
    static QHash<QString, QIcon> cache;
    if (const auto it = cache.constFind(suffix); it != cache.cend()) {
        return *it;
    }
    static const QFileIconProvider provider;
    // The file does not have to exist: Windows answers by the extension.
    const auto icon = provider.icon(QFileInfo(u"file."_s + suffix));
    cache.insert(suffix, icon);
    return icon;
}

QString sizeText(qint64 bytes)
{
    constexpr auto kilo = 1000.0;
    const auto locale = QLocale(QLocale::Spanish);
    if (bytes >= kilo * kilo * kilo) {
        return u"%1 GB"_s.arg(locale.toString(bytes / (kilo * kilo * kilo), 'f', bytes >= 10 * kilo * kilo * kilo ? 0 : 1));
    }
    if (bytes >= kilo * kilo) {
        return u"%1 MB"_s.arg(locale.toString(qRound64(bytes / (kilo * kilo))));
    }
    return u"%1 KB"_s.arg(locale.toString(qRound64(bytes / kilo)));
}

QString timeText(const QDateTime &time)
{
    // Shown in the time of this computer: a sync result keeps its time in UTC.
    const auto local = time.toLocalTime();
    const auto locale = QLocale(QLocale::Spanish);
    const auto hour = locale.toString(local.time(), u"HH:mm"_s);
    const auto days = QDate::currentDate().daysTo(local.date());
    if (days == 0) {
        //: %1 is a time, for example «15:42»
        return QCoreApplication::translate("OCC::MainWindowUtils", "today %1").arg(hour);
    }
    if (days == 1) {
        //: %1 is a time, for example «08:00»
        return QCoreApplication::translate("OCC::MainWindowUtils", "tomorrow %1").arg(hour);
    }
    if (days == -1) {
        //: %1 is a time, for example «15:42»
        return QCoreApplication::translate("OCC::MainWindowUtils", "yesterday %1").arg(hour);
    }
    return locale.toString(local, u"dd/MM/yyyy HH:mm"_s);
}

void scanFolders(QObject *context, const QString &root, const QStringList &names, std::function<void(const QHash<QString, LocalUsage> &)> done)
{
    QPointer<QObject> guard(context);
    std::thread([guard, root, names, done = std::move(done)] {
        QHash<QString, LocalUsage> usage;
        for (const auto &name : names) {
            LocalUsage folder;
            QDirIterator it(name.isEmpty() ? root : QDir(root).filePath(name), QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                it.next();
                const auto info = it.fileInfo();
                if (info.fileName().startsWith(u".sync_"_s)) {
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
                folder.bytes += info.size();
                const auto modified = info.lastModified();
                if (!folder.lastModified.isValid() || modified > folder.lastModified) {
                    folder.lastModified = modified;
                }
            }
            usage.insert(name, folder);
        }
        QMetaObject::invokeMethod(
            qApp,
            [guard, usage, done] {
                if (guard) {
                    done(usage);
                }
            },
            Qt::QueuedConnection);
    }).detach();
}

QString projectsCachePath(const QString &configDir, const QString &accountId)
{
    static const QRegularExpression notInFileName(u"[<>:\"/\\|?*]"_s);
    return QDir(configDir).filePath(u"cmdc_proyectos_%1.json"_s.arg(QString(accountId).replace(notInFileName, u"_"_s)));
}

QString activityHistoryPath(const QString &configDir, const QString &accountId)
{
    return QDir(configDir).filePath(u"cmdc_actividad_%1.json"_s.arg(accountId));
}

bool saveJsonArray(const QString &path, const QJsonArray &array)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(QJsonDocument(array).toJson(QJsonDocument::Compact));
    return file.commit();
}

QJsonArray loadJsonArray(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QJsonDocument::fromJson(file.readAll()).array();
}

QString projectFolderOf(const QString &relativePath)
{
    const auto parts = relativePath.split(u'/', Qt::SkipEmptyParts);
    return parts.size() > 1 ? parts.first() : QString();
}

QDateTime davTime(QString text)
{
    text.replace(u"GMT"_s, u"+0000"_s);
    return QDateTime::fromString(text, Qt::RFC2822Date);
}

void keepColumnWidths(QHeaderView *header, int nameColumn, int nameWidth, const QString &key)
{
    const auto group = u"MainWindowColumns"_s;
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setStretchLastSection(true);
    header->resizeSection(nameColumn, nameWidth);
    // Only widths kept for these same columns; the last one stretches whatever it was.
    const auto kept = ConfigFile::settingsWithGroup(group)->value(key).toList();
    if (kept.size() == header->count()) {
        for (auto column = 0; column < header->count() - 1; ++column) {
            if (const auto width = kept.at(column).toInt(); width >= header->minimumSectionSize()) {
                header->resizeSection(column, width);
            }
        }
    }
    // Written once the person stops dragging, not at every pixel.
    auto *save = new QTimer(header);
    save->setSingleShot(true);
    save->setInterval(Metrics::columnWidthsSaveDelay);
    QObject::connect(save, &QTimer::timeout, header, [header, group, key] {
        QVariantList widths;
        for (auto column = 0; column < header->count(); ++column) {
            widths.append(header->sectionSize(column));
        }
        ConfigFile::settingsWithGroup(group)->setValue(key, widths);
    });
    QObject::connect(header, &QHeaderView::sectionResized, save, qOverload<>(&QTimer::start));
}

QLabel *mutedLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setStyleSheet(u"color:%1"_s.arg(Metrics::colorMuted.name()));
    return label;
}

QLabel *errorLabel(QWidget *parent)
{
    auto *label = new QLabel(parent);
    label->setObjectName(u"error"_s);
    label->setWordWrap(true);
    label->setStyleSheet(u"color:%1"_s.arg(Metrics::colorError.name()));
    label->hide();
    return label;
}

void showError(QLabel *label, const QString &text)
{
    label->setText(text);
    label->setVisible(!text.isEmpty());
}

void setTextIfIdle(QLineEdit *edit, const QString &text)
{
    if (!edit->hasFocus() && edit->text() != text) {
        edit->setText(text);
    }
}

QLineEdit *passwordField(QWidget *parent)
{
    auto *edit = new QLineEdit(parent);
    edit->setEchoMode(QLineEdit::Password);
    auto *show = edit->addAction(octicon(u"eye"_s, Metrics::colorMuted), QLineEdit::TrailingPosition);
    show->setObjectName(u"showPassword"_s);
    show->setCheckable(true);
    show->setToolTip(QCoreApplication::translate("OCC::MainWindowUtils", "Show the password"));
    QObject::connect(show, &QAction::toggled, edit, [edit, show](bool shown) {
        edit->setEchoMode(shown ? QLineEdit::Normal : QLineEdit::Password);
        show->setIcon(octicon(shown ? u"eye-closed"_s : u"eye"_s, Metrics::colorMuted));
        show->setToolTip(shown ? QCoreApplication::translate("OCC::MainWindowUtils", "Hide the password")
                               : QCoreApplication::translate("OCC::MainWindowUtils", "Show the password"));
    });
    return edit;
}

QWidget *pageHeading(const QString &icon, QLabel **title, QLabel **description)
{
    auto *box = new QWidget;
    auto *layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, Metrics::setupSpacing);
    layout->setSpacing(Metrics::panelSpacing);
    auto *image = new QLabel(box);
    image->setPixmap(octicon(icon, Metrics::colorMuted, Metrics::setupIconSize).pixmap(Metrics::setupIconSize));
    image->setAlignment(Qt::AlignHCenter);
    *title = new QLabel(box);
    auto font = (*title)->font();
    font.setPointSizeF(font.pointSizeF() * Metrics::setupTitleScale);
    font.setBold(true);
    (*title)->setFont(font);
    (*title)->setAlignment(Qt::AlignHCenter);
    *description = mutedLabel({}, box);
    (*description)->setAlignment(Qt::AlignHCenter);
    layout->addWidget(image);
    layout->addWidget(*title);
    layout->addWidget(*description);
    return box;
}

} // namespace OCC::MainWindowUtils
