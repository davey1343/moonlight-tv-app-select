#pragma once

#include "lvgl.h"
#include "uuidstr.h"

/**
 * The launch card: one centred card on a dark backdrop, shown while a game is starting (waiting for the host,
 * setting the controller type, connecting). It replaces Moonlight's own tips, "Connecting..." box and
 * waiting screen. Shows the game's cover, its name, a status line, the controller type it will use and,
 * when launched with the "controller_button" launch param, "Press [shape] to switch your controller to this TV".
 *
 * When the stream opens, the card turns into a small pill at the bottom for a few seconds.
 *
 * Lives on the system layer so it stays put while the screens behind it change.
 */

/** Which game is starting: its name (for the title and controller type) and where its cover is cached */
void controller_hint_set_app(const char *app_name, const uuidstr_t *host_uuid, int app_id);

/** Show the launch card (no-op if already shown) */
void controller_hint_show();

/** Change the status line, e.g. "Connecting…" (NULL hides it) */
void controller_hint_set_status(const char *status);

/** The stream is up: shrink to the bottom pill and hide it after a few seconds */
void controller_hint_stream_started();

/** Hide everything after the given delay in ms (0 = now) */
void controller_hint_hide_after(uint32_t delay_ms);

/** Start loading the cover in the background (once per game); shown on the card when ready */
void controller_hint_load_cover();
