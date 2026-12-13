// SPDX-License-Identifier: GPL-2.0-or-later

#include "swipefilter.h"
#include "logging.h"

#include "input_event.h"

namespace KWinTouchpadFilter
{

// Position in KWin's input chain. Filters run in ascending order and the first
// one returning true stops processing. In KWin 6.6.7 the relevant part is:
//
//   ... LockScreen, ScreenEdge, DragAndDrop, WindowSelector, TabBox,
//       GlobalShortcut, ...
//
// TabBox is strictly before GlobalShortcut (where the built-in gestures are
// recognised) and strictly after LockScreen (which already swallows gestures
// while the screen is locked). None of the filters in between handle swipes.
// Using a weight strictly below GlobalShortcut means correctness does not
// depend on how KWin orders filters that share a weight.
SwipeFilter::SwipeFilter()
    : KWin::InputEventFilter(KWin::InputFilterOrder::TabBox)
{
}

bool SwipeFilter::swipeGestureBegin(KWin::PointerSwipeGestureBeginEvent *event)
{
    const bool swallow = m_suppressor.begin(event->fingerCount);
    qCDebug(KTF_LOG) << "swipe begin:" << event->fingerCount << "fingers,"
                     << (swallow ? "swallowed" : "passed through");
    return swallow;
}

bool SwipeFilter::swipeGestureUpdate(KWin::PointerSwipeGestureUpdateEvent *event)
{
    Q_UNUSED(event)
    // No logging here: updates arrive at touchpad frame rate.
    return m_suppressor.update();
}

bool SwipeFilter::swipeGestureEnd(KWin::PointerSwipeGestureEndEvent *event)
{
    Q_UNUSED(event)
    const bool swallow = m_suppressor.end();
    qCDebug(KTF_LOG) << "swipe end," << (swallow ? "swallowed" : "passed through");
    return swallow;
}

bool SwipeFilter::swipeGestureCancelled(KWin::PointerSwipeGestureCancelEvent *event)
{
    Q_UNUSED(event)
    const bool swallow = m_suppressor.cancel();
    qCDebug(KTF_LOG) << "swipe cancel," << (swallow ? "swallowed" : "passed through");
    return swallow;
}

} // namespace KWinTouchpadFilter
