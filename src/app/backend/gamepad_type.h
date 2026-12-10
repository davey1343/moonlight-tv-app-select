#pragma once

#include <stdbool.h>

#include "lvgl.h"

/**
 * Per-game emulated controller type for Vibepollo.
 *
 * Vibepollo itself is the one list: each app in Vibepollo can carry a "gamepad" field (vhf_ds5, vhf_xbox...,
 * or "default"). Moonlight on the TV and Home Assistant both read and write that field, so a change made in
 * either place is what the TV uses next time, however the game is started.
 *
 * Before a game starts, the TV reads the game's type from Vibepollo and writes it to Vibepollo's "gamepad"
 * setting (PATCH /api/config); Vibepollo applies it when the stream starts, so nothing restarts.
 *
 * Settings, in vibepollo.ini in the app's config folder:
 *   url=https://192.168.1.105:47990
 *   token=<Vibepollo API token: /api/apps GET+POST, /api/config GET+PATCH>
 *   default=xbox          (type for games with no choice of their own)
 *
 * Badge images can be overridden by putting pad_<type>.png in a "badges" folder next to vibepollo.ini.
 */

typedef enum gamepad_type_t {
    GAMEPAD_TYPE_DEFAULT = 0,
    GAMEPAD_TYPE_DS5,
    GAMEPAD_TYPE_DS4,
    GAMEPAD_TYPE_XBOX,
    GAMEPAD_TYPE_XBOX_ONE,
    GAMEPAD_TYPE_SWITCH,
    GAMEPAD_TYPE_COUNT,
} gamepad_type_t;

/** Name shown to the user: "DualSense", "Xbox Series"... */
const char *gamepad_type_name(gamepad_type_t type);

/** Type saved for this game in Vibepollo, as last read (GAMEPAD_TYPE_DEFAULT if none) */
gamepad_type_t gamepad_type_get(const char *app_name);

/** Save the type for this game in Vibepollo (in the background; shown straight away) */
void gamepad_type_set(const char *app_name, gamepad_type_t type);

/** The type a game will use: its own, or the default from vibepollo.ini (Xbox if not set) */
gamepad_type_t gamepad_type_effective(const char *app_name);

/** The default type from vibepollo.ini */
gamepad_type_t gamepad_type_default();

/** Badge image for a type (never DEFAULT), or NULL. large: for the launch card, otherwise for a game tile */
const lv_img_dsc_t *gamepad_type_badge(gamepad_type_t type, bool large);

/** true if vibepollo.ini has a URL and a token */
bool gamepad_type_api_configured();

typedef void (*gamepad_type_done_cb)(bool ok, void *userdata);

/** Read every game's type from Vibepollo in the background, then call cb (may be NULL) on the main thread */
void gamepad_type_refresh(gamepad_type_done_cb cb, void *userdata);

/**
 * Read this game's type from Vibepollo and write it to Vibepollo's controller setting, in the background, then
 * call cb on the main thread. Calls cb straight away (ok=false) if the API isn't configured.
 */
void gamepad_type_apply(const char *app_name, gamepad_type_done_cb cb, void *userdata);
