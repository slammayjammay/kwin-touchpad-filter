// SPDX-License-Identifier: GPL-2.0-or-later
//
// Thin glue between KWin's input chain and SwipeSuppressor. This is the only
// file that overrides KWin virtual methods, so it is the first place to look
// when a new KWin version changes the InputEventFilter interface.

#pragma once

#include "swipesuppressor.h"

#include "input.h"

namespace KWinTouchpadFilter
{

class SwipeFilter : public KWin::InputEventFilter
{
public:
    SwipeFilter();

    // Only touchpad swipes are overridden. Everything else (pointer motion,
    // scrolling, taps, pinch, hold, keyboard, touchscreen) falls through to
    // InputEventFilter's defaults, which return false ("not handled").
    bool swipeGestureBegin(KWin::PointerSwipeGestureBeginEvent *event) override;
    bool swipeGestureUpdate(KWin::PointerSwipeGestureUpdateEvent *event) override;
    bool swipeGestureEnd(KWin::PointerSwipeGestureEndEvent *event) override;
    bool swipeGestureCancelled(KWin::PointerSwipeGestureCancelEvent *event) override;

private:
    SwipeSuppressor m_suppressor;
};

} // namespace KWinTouchpadFilter
