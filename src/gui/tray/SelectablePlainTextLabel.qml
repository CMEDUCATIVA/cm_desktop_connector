/*
 * SPDX-FileCopyrightText: 2026 CMEDUCATIVA
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

import QtQuick

// CM Desktop Connector: a read-only plain-text label whose text can be selected with the mouse and copied
// (Ctrl+C or the context menu). For texts worth copying (errors, account, server); not for labels inside
// clickable rows or buttons, where selecting would swallow the click.
TextEdit {
    readOnly: true
    selectByMouse: true
    persistentSelection: false
    textFormat: TextEdit.PlainText
    activeFocusOnPress: true
    selectionColor: palette.highlight
    selectedTextColor: palette.highlightedText
    color: palette.windowText
}
