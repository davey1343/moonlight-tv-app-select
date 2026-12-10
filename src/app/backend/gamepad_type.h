#pragma once

#include <stdbool.h>

#include "lvgl.h"

/**
 * Per-game emulated controller type for Vibepollo.
 *
 * Each game can have its own type (DualSense, DS4, Xbox...). Before a game starts, the type is written to
 * Vibepollo's "gamepad" setting through its API (PATCH /api/config); Vibepollo applies it when the next
 * stream starts, so nothing restarts.
 *
 * Files in the app's config folder:
 *  - vibepollo.ini        url=https://192.168.1.105:47990
 *                         token=<Vibepollo API token with /api/config GET+PATCH>
 *                         default=xbox          (type for games with no choice of their own)
 *  - controller-types.ini one "<game name>=<type>" line per game that has its own type
 *
 * Badge images can be overridden by putting pad_<type>.png in a "badges" folder next to these files.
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

/** Short id used in the ini files: default, ds5, ds4, xbox, xbox_one, switch */
const char *gamepad_type_id(gamepad_type_t type);

/** Name shown to the user: "DualSense", "Xbox Series"... */
const char *gamepad_type_name(gamepad_type_t type);

/** Type saved for this game (GAMEPAD_TYPE_DEFAULT if none) */
gamepad_type_t gamepad_type_get(const char *app_name);

/** Save the type for this game (GAMEPAD_TYPE_DEFAULT removes it) */
void gamepad_type_set(const char *app_name, gamepad_type_t type);

/** The type a game will actually use: its own, or the default from vibepollo.ini (Xbox if not set) */
gamepad_type_t gamepad_type_effective(const char *app_name);

/** The default type from vibepollo.ini */
gamepad_type_t gamepad_type_default();

/** Badge image for a type (never DEFAULT), or NULL. large: for the launch card, otherwise for a game tile */
const lv_img_dsc_t *gamepad_type_badge(gamepad_type_t type, bool large);

/** true if vibepollo.ini has a URL and a token */
bool gamepad_type_api_configured();

typedef void (*gamepad_type_apply_cb)(bool ok, void *userdata);

/**
 * Write the game's effective type to Vibepollo on a background thread, then call cb on the main thread.
 * Calls cb straight away (ok=false) if the API isn't configured. Gives up after a few seconds.
 */
void gamepad_type_apply(const char *app_name, gamepad_type_apply_cb cb, void *userdata);
