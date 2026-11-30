#pragma once

#include "lvgl.h"

/**
 * A small pill at the bottom of the screen: "Press [shape] Square to switch your controller to this TV",
 * plus a line with the in-stream menu shortcut.
 *
 * Only shown when the app was launched with the "controller_button" launch param (square/circle/triangle/cross),
 * e.g. by Home Assistant. Lives on the system layer so it stays visible across the waiting screen, the
 * "Connecting..." dialog and the first seconds of the stream.
 */

/** Show the hint (no-op if already shown, or no controller_button launch param) */
void controller_hint_show();

/** Hide the hint after the given delay in ms (0 = now) */
void controller_hint_hide_after(uint32_t delay_ms);

/** Start downloading the "cover_url" launch param in the background (once); shown on the hint when ready */
void controller_hint_load_cover();
