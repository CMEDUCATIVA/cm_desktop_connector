/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QColor>

#include <chrono>

/**
 * @brief Sizes, colours and timings of the main window (UI-87), so that no widget carries loose numbers.
 */
namespace OCC::MainWindowMetrics
{

// Window
constexpr int minimumWidth = 900;
constexpr int minimumHeight = 640;
constexpr int defaultWidth = 1060;
constexpr int defaultHeight = 760;

// Information panel: Account | Statistics | Control
constexpr int accountColumnWidth = 230;
constexpr int controlColumnWidth = 290;
constexpr int panelMargin = 10;
constexpr int panelSpacing = 6;

// Segmented bars of the statistics column
constexpr int barHeight = 4;
constexpr int barGap = 2;
constexpr int swatchSize = 8;

// Control buttons
constexpr int controlButtonSize = 34;
constexpr int pauseButtonSize = 44;
constexpr int iconSize = 16;
constexpr int pauseIconSize = 20;

// Colours (UI-87, validated palette of the prototype)
inline const QColor colorCm{0x1f, 0x4e, 0x79}; // what CM Desktop Connector uses
inline const QColor colorOther{0x79, 0xa8, 0xd6}; // other programs / only in the cloud
inline const QColor colorFree{0xec, 0xec, 0xec}; // free space, empty track
inline const QColor colorFull{0xda, 0x26, 0x26}; // disk almost full
inline const QColor colorOk{0x1a, 0x7f, 0x37};
inline const QColor colorSync{0x09, 0x69, 0xda};
inline const QColor colorPaused{0xbf, 0x87, 0x00};
inline const QColor colorError{0xcf, 0x22, 0x2e};
inline const QColor colorMuted{0x57, 0x60, 0x6a};
inline const QColor colorText{0x1f, 0x23, 0x28};

// «Projects» tab (UI-87): column widths, row height, detail column and the «Synced» bar
constexpr int projectsNumberWidth = 56;
constexpr int projectsNameWidth = 280; // where the name starts: the person can widen it, the last column takes what is left
constexpr int projectsSyncedWidth = 120;
constexpr int projectsSizeWidth = 80;
constexpr int projectsOnComputerWidth = 90;
constexpr int projectsPendingWidth = 110;
constexpr int projectsModifiedWidth = 132;
constexpr int projectsRowHeight = 22;
constexpr int projectsPageSize = 20; // top-level projects added to the list each time it reaches the bottom
constexpr int projectsDetailWidth = 280;
constexpr int projectsDetailIconSize = 32;
constexpr int syncedBarHeight = 16;
constexpr double syncedBarFontScale = 0.85; // the text inside the banner, a little smaller than the row text
constexpr double percentFull = 100.0;
constexpr qint64 itemProgressBytes = 64 * 1024; // in the progress, each item of a run weighs this much besides its content (one request)
constexpr int detailButtonPaddingV = 4;
constexpr int detailButtonPaddingH = 8;
constexpr int folderBadgeSize = 10; // the state badge over the folder icon
constexpr int confirmSelectionAbove = 15; // «Select all» / «Clear all» ask first above this many projects

// «Activity» tab (UI-87)
constexpr int filesTabTitleLength = 40; // the tab of a project's contents shortens longer names with «…»
constexpr int fileActivityLimit = 500; // files kept in the list and between sessions; the oldest go first
constexpr int activityProjectWidth = 240;
constexpr int activityNameWidth = 260;
constexpr int filesNameWidth = 320; // a project's contents: the name starts this wide
constexpr int filesVersionWidth = 60; // «V12»
constexpr std::chrono::milliseconds columnWidthsSaveDelay{500}; // the widths are kept this long after the last change

inline const QColor colorFolder{0x2b, 0x6c, 0xb0}; // a project that syncs
inline const QColor colorSubfolder{0xe0, 0xa8, 0x30}; // a folder inside a project, yellow as in the Windows Explorer
inline const QColor colorFolderOff{0xb1, 0xb8, 0xc0}; // a project that does not sync
inline const QColor colorFaint{0x8c, 0x95, 0x9f}; // «—», «Does not sync»
inline const QColor colorRowAlternate{0xf7, 0xf7, 0xf7};
inline const QColor colorBarBorder{0xd0, 0xd0, 0xd0};
// Filled banners carry white text: every fill keeps a contrast of at least 4.5:1 with white (WCAG AA).
inline const QColor colorBarPaused{0x9a, 0x67, 0x00};
constexpr int syncedBarRadius = 3;
// A banner with something under way but no percentage yet: a stripe this wide crosses it in this time
constexpr double busyStripeWidth = 0.3;
constexpr std::chrono::milliseconds busyStripePeriod{1200};
constexpr std::chrono::milliseconds busyStripeFrame{40};

// «New account» tab (UI-87): a centred column, as in the prototype
constexpr int setupColumnWidth = 520;
constexpr int setupTopMargin = 24;
constexpr int setupSpacing = 8;
constexpr int setupIconSize = 40;
constexpr double setupTitleScale = 1.3;
constexpr int setupIndent = 22; // the fields of the manual proxy, under their option
constexpr int setupBusyHeight = 6;
constexpr int setupMaximumPort = 65535;
constexpr int setupMaximumFolderMb = 999999;

// A disk with less than this share free is shown as almost full
constexpr double diskAlmostFullRatio = 0.10;

// «Light mode» limits (KB/s), applied while the light mode button is on
constexpr int lightModeDownloadLimit = 500;
constexpr int lightModeUploadLimit = 250;

// Refresh of the statistics and the «last sync» line
constexpr std::chrono::seconds refreshInterval{30};
constexpr std::chrono::seconds waitTick{1}; // the seconds shown while waiting for the CDE
// A check is applied this long after the last one, so several clicks in a row make one request to the CDE.
constexpr std::chrono::milliseconds applyChoiceDelay{1500};
constexpr std::chrono::seconds projectsLoadLimit{120}; // the list of projects is given up after this long
constexpr int projectsListRetries = 1; // a request for the list lost on its way (network access renewed) is repeated this often
constexpr std::chrono::minutes projectsListMaxAge{60}; // a list of projects kept this recently is shown without asking the CDE again
constexpr std::chrono::seconds waitCounterDelay{5}; // the seconds waited are shown only from this long on
constexpr std::chrono::milliseconds filesRefreshDelay{300}; // the states of a project's contents follow the sync this often at most
constexpr std::chrono::seconds filesSlowListing{5}; // a project's contents that take longer say why they may be waiting
constexpr std::chrono::milliseconds foundRefreshDelay{250}; // what an exploration finds is shown this often at most
// A search for changes shorter than this shows nothing: the rows would turn grey for an instant.
constexpr std::chrono::milliseconds checkingShowDelay{1000};
// How far a search for changes goes before it ends: its total comes from the last sync, and new items may be found.
constexpr double checkingPercentCap = 99.0;
constexpr std::chrono::milliseconds progressHold{800}; // a choice applied shows its full bar this long before «Synced»
constexpr int filesPrefetchFolders = 20; // folders of a listing that are listed ahead, so that they open at once
constexpr int httpNotFound = 404; // the CDE answers this for a folder that does not exist
constexpr std::chrono::seconds activitySaveDelay{2}; // the activity is written this long after the last change

// «Hasta mañana» resumes at this hour
constexpr int resumeTomorrowHour = 8;

} // namespace OCC::MainWindowMetrics
