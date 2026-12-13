// SPDX-License-Identifier: GPL-2.0-or-later
//
// Plugin entry point. The factory macro embeds KWin's full version
// ("org.kde.kwin.EffectPluginFactory6.6.7") in the plugin's metadata; KWin
// compares it before loading the library and skips the plugin on mismatch
// (PluginEffectLoader::factory in effectloader.cpp). A build for one KWin
// version is therefore never loaded into a different one.

#include "effect.h"

namespace KWinTouchpadFilter
{

KWIN_EFFECT_FACTORY(TouchpadFilterEffect, "metadata.json")

} // namespace KWinTouchpadFilter

#include "main.moc"
