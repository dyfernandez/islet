// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/clipboardwriter.h"

#include <QClipboard>
#include <QGuiApplication>

void ClipboardWriter::copy(const QString &text)
{
    // No Wayland só vale logo depois de um clique do usuário numa janela do programa, que é
    // exatamente quando o botão chama isto.
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}
