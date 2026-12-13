// SPDX-License-Identifier: GPL-2.0-or-later

#include "effect.h"
#include "logging.h"

#include "input.h"

namespace KWinTouchpadFilter
{

TouchpadFilterEffect::TouchpadFilterEffect()
{
    KWin::InputRedirection *redirection = KWin::input();
    if (!redirection) {
        // Should not happen on a Wayland session; fail safe rather than crash.
        qCWarning(KTF_LOG) << "KWin input redirection unavailable; not filtering";
        return;
    }

    m_filter = std::make_unique<SwipeFilter>();
    redirection->installInputEventFilter(m_filter.get());

    qCInfo(KTF_LOG).nospace() << "active: swallowing touchpad swipes with "
                              << SwipeSuppressor::MinimumFingers
                              << "+ fingers (built against KWin " << KTF_KWIN_BUILD_VERSION << ")";
}

TouchpadFilterEffect::~TouchpadFilterEffect()
{
    if (m_filter) {
        qCInfo(KTF_LOG) << "unloading: built-in touchpad gestures restored";
    }
    // m_filter's destructor uninstalls it from KWin's input chain.
}

bool TouchpadFilterEffect::isActive() const
{
    return false;
}

} // namespace KWinTouchpadFilter
