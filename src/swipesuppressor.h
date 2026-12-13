// SPDX-License-Identifier: GPL-2.0-or-later
//
// Pure decision logic for kwin-touchpad-filter. Deliberately has no KWin or
// Qt dependency so it can be unit tested on its own (tests/).

#pragma once

namespace KWinTouchpadFilter
{

// Decides, once per touchpad swipe sequence, whether the whole sequence is
// swallowed.
//
// KWin reports the finger count only on the "begin" event; update/end/cancel
// carry no finger count (see input_event.h in KWin 6.6.7). So the decision made
// at begin has to be remembered until the sequence finishes, and every event
// of a sequence must get the same answer. Swallowing a begin but letting its
// end through (or the reverse) would hand KWin's gesture recognizer half a
// gesture.
class SwipeSuppressor
{
public:
    // KWin's own GlobalShortcutFilter treats swipes with >= 3 fingers as
    // global gestures (input.cpp, GlobalShortcutFilter::swipeGestureBegin),
    // so this threshold matches exactly the swipes KWin would act on.
    static constexpr int MinimumFingers = 3;

    // Each method returns true if the event should be swallowed.

    bool begin(int fingerCount)
    {
        // A begin always starts a new sequence, even if the previous one never
        // saw an end/cancel, so the decision is re-evaluated unconditionally.
        m_suppressing = fingerCount >= MinimumFingers;
        return m_suppressing;
    }

    bool update() const
    {
        return m_suppressing;
    }

    bool end()
    {
        return finish();
    }

    bool cancel()
    {
        return finish();
    }

    bool isSuppressing() const
    {
        return m_suppressing;
    }

private:
    bool finish()
    {
        const bool swallowed = m_suppressing;
        m_suppressing = false;
        return swallowed;
    }

    bool m_suppressing = false;
};

} // namespace KWinTouchpadFilter
