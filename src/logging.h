// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QLoggingCategory>

// Messages appear in the user journal under the KWin service, e.g.
//   journalctl --user -b -u plasma-kwin_wayland | grep kwin_touchpad_filter
// Per-gesture debug output is off by default; enable it with
//   QT_LOGGING_RULES="kwin_touchpad_filter.debug=true"
// in KWin's environment.
Q_DECLARE_LOGGING_CATEGORY(KTF_LOG)
