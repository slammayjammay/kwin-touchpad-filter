// SPDX-License-Identifier: GPL-2.0-or-later
//
// The plugin is packaged as a KWin effect only so that it gets a checkbox in
// System Settings > Desktop Effects and can be switched on and off at runtime.
// It never paints anything.

#pragma once

#include "swipefilter.h"

#include "effect/effect.h"

#include <memory>

namespace KWinTouchpadFilter
{

class TouchpadFilterEffect : public KWin::Effect
{
    Q_OBJECT

public:
    TouchpadFilterEffect();
    ~TouchpadFilterEffect() override;

    // Effects that report active are put into KWin's paint pipeline every
    // frame (EffectsHandler::startPaint). This one never paints, so it opts
    // out entirely and costs nothing per frame.
    bool isActive() const override;

private:
    // Lifetime of the filter == lifetime of the effect. Destroying the filter
    // removes it from KWin's input chain (InputEventFilter::~InputEventFilter
    // calls uninstallInputEventFilter), so unloading the effect can never
    // leave a dangling filter behind.
    std::unique_ptr<SwipeFilter> m_filter;
};

} // namespace KWinTouchpadFilter
