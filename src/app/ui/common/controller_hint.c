#include "controller_hint.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "app_launch.h"
#include "app.h"
#include "backend/gamepad_type.h"
#include "util/bus.h"
#include "util/path.h"
#include "logging.h"

#include <SDL.h>
#include <SDL_image.h>
#include <curl/curl.h>
#include "draw/sdl/lv_draw_sdl.h"
#include "lv_sdl_img.h"

/* Cover art box on the card (the image is scaled to fit inside) */
#define COVER_BOX_W 300
#define COVER_BOX_H 340
#define COVER_MAX_BYTES (6 * 1024 * 1024)
/* How long the small pill stays at the bottom once the game is up */
#define PILL_SHOW_MS 10000

/* Dim colours: the TVs are OLEDs, so keep it low-key */
#define TITLE_COLOR 0xC8C8C8
#define TEXT_COLOR 0x9A9A9A
#define SUBTEXT_COLOR 0x6E6E6E
#define BADGE_OPA LV_OPA_50
#define SHAPE_SQUARE_COLOR 0xB07AA1
#define SHAPE_CIRCLE_COLOR 0xC0605A
#define SHAPE_TRIANGLE_COLOR 0x4FA89A
#define SHAPE_CROSS_COLOR 0x6A8CC7

typedef enum {
    HINT_BUTTON_NONE = 0,
    HINT_BUTTON_SQUARE,
    HINT_BUTTON_CIRCLE,
    HINT_BUTTON_TRIANGLE,
    HINT_BUTTON_CROSS,
} hint_button_t;

/* What's starting */
static char app_name[256];
static uuidstr_t app_host;
static int app_id = 0;
static bool app_set = false;

/* Big card on a backdrop, or the small pill once the stream is up */
static lv_obj_t *backdrop = NULL;
static lv_obj_t *pill = NULL;
static lv_obj_t *cover_img = NULL;
static lv_obj_t *status_label = NULL;
static lv_obj_t *status_spinner = NULL;
static lv_timer_t *hide_timer = NULL;
static char status_text[192] = "";

/* The cover is loaded once per game; a generation number drops results for a previous game */
static int cover_generation = 0;
static bool cover_requested = false;
static lv_img_dsc_t cover_dsc;
static lv_sdl_img_data_t cover_data;
static bool cover_ready = false;

static void cover_attach();

static void destroy_views();

static const char *current_name() {
    if (app_set && app_name[0] != '\0') {
        return app_name;
    }
    const app_launch_params_t *params = app_launch_params_current();
    if (params != NULL && params->default_app_name != NULL && params->default_app_name[0] != '\0') {
        return params->default_app_name;
    }
    return NULL;
}

static hint_button_t hint_button() {
    const app_launch_params_t *params = app_launch_params_current();
    if (params == NULL || params->controller_button == NULL) {
        return HINT_BUTTON_NONE;
    }
    const char *b = params->controller_button;
    if (strcasecmp(b, "square") == 0) {
        return HINT_BUTTON_SQUARE;
    } else if (strcasecmp(b, "circle") == 0) {
        return HINT_BUTTON_CIRCLE;
    } else if (strcasecmp(b, "triangle") == 0) {
        return HINT_BUTTON_TRIANGLE;
    } else if (strcasecmp(b, "cross") == 0 || strcasecmp(b, "x") == 0) {
        return HINT_BUTTON_CROSS;
    }
    return HINT_BUTTON_NONE;
}

static lv_obj_t *shape_create(lv_obj_t *parent, hint_button_t button) {
    lv_coord_t size = LV_DPX(16);
    lv_coord_t stroke = LV_DPX(2);
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, size, size);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    switch (button) {
        case HINT_BUTTON_SQUARE:
        case HINT_BUTTON_CIRCLE: {
            uint32_t color = button == HINT_BUTTON_SQUARE ? SHAPE_SQUARE_COLOR : SHAPE_CIRCLE_COLOR;
            lv_obj_set_style_border_width(box, stroke, 0);
            lv_obj_set_style_border_color(box, lv_color_hex(color), 0);
            lv_obj_set_style_border_opa(box, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(box, button == HINT_BUTTON_CIRCLE ? LV_RADIUS_CIRCLE : LV_DPX(2), 0);
            break;
        }
        case HINT_BUTTON_TRIANGLE: {
            static lv_point_t points[4];
            points[0] = (lv_point_t) {size / 2, stroke};
            points[1] = (lv_point_t) {size - stroke, size - stroke};
            points[2] = (lv_point_t) {stroke, size - stroke};
            points[3] = points[0];
            lv_obj_t *line = lv_line_create(box);
            lv_line_set_points(line, points, 4);
            lv_obj_set_style_line_width(line, stroke, 0);
            lv_obj_set_style_line_color(line, lv_color_hex(SHAPE_TRIANGLE_COLOR), 0);
            lv_obj_set_style_line_rounded(line, true, 0);
            break;
        }
        case HINT_BUTTON_CROSS: {
            static lv_point_t a[2], b[2];
            a[0] = (lv_point_t) {stroke, stroke};
            a[1] = (lv_point_t) {size - stroke, size - stroke};
            b[0] = (lv_point_t) {size - stroke, stroke};
            b[1] = (lv_point_t) {stroke, size - stroke};
            lv_obj_t *line1 = lv_line_create(box);
            lv_line_set_points(line1, a, 2);
            lv_obj_t *line2 = lv_line_create(box);
            lv_line_set_points(line2, b, 2);
            lv_obj_t *lines[] = {line1, line2};
            for (int i = 0; i < 2; i++) {
                lv_obj_set_style_line_width(lines[i], stroke, 0);
                lv_obj_set_style_line_color(lines[i], lv_color_hex(SHAPE_CROSS_COLOR), 0);
                lv_obj_set_style_line_rounded(lines[i], true, 0);
            }
            break;
        }
        default:
            break;
    }
    return box;
}

static const char *button_name(hint_button_t button) {
    switch (button) {
        case HINT_BUTTON_SQUARE:
            return "Square";
        case HINT_BUTTON_CIRCLE:
            return "Circle";
        case HINT_BUTTON_TRIANGLE:
            return "Triangle";
        case HINT_BUTTON_CROSS:
            return "Cross";
        default:
            return "";
    }
}

static lv_obj_t *plain_box(lv_obj_t *parent) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    return obj;
}

static lv_obj_t *text(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *str) {
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, str);
    return label;
}

/* "[badge] DualSense controller" */
static void controller_row(lv_obj_t *parent, bool large) {
    gamepad_type_t type = gamepad_type_effective(current_name());
    lv_obj_t *row = plain_box(parent);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, LV_DPX(10), 0);
    const lv_img_dsc_t *badge = gamepad_type_badge(type, large);
    if (badge != NULL) {
        lv_obj_t *img = lv_img_create(row);
        lv_img_set_src(img, badge);
        lv_obj_set_style_img_opa(img, BADGE_OPA, 0);
    }
    lv_obj_t *label = text(row, lv_theme_get_font_small(parent), TEXT_COLOR, "");
    lv_label_set_text_fmt(label, "%s controller", gamepad_type_name(type));
}

/* "Press [shape] Square to switch your controller to this TV" */
static void button_row(lv_obj_t *parent) {
    hint_button_t button = hint_button();
    if (button == HINT_BUTTON_NONE) {
        return;
    }
    lv_obj_t *row = plain_box(parent);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, LV_DPX(8), 0);
    text(row, lv_theme_get_font_small(parent), TEXT_COLOR, "Press");
    shape_create(row, button);
    lv_obj_t *rest = text(row, lv_theme_get_font_small(parent), TEXT_COLOR, "");
    lv_label_set_text_fmt(rest, "%s to switch your controller to this TV", button_name(button));
}

static void apply_status() {
    if (status_label == NULL) {
        return;
    }
    lv_label_set_text(status_label, status_text);
    if (status_text[0] == '\0') {
        lv_obj_add_flag(lv_obj_get_parent(status_label), LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(lv_obj_get_parent(status_label), LV_OBJ_FLAG_HIDDEN);
    }
}

void controller_hint_set_app(const char *name, const uuidstr_t *host_uuid, int id) {
    const char *old = current_name();
    bool changed = name == NULL || old == NULL || strcmp(old, name) != 0 || id != app_id;
    SDL_strlcpy(app_name, name != NULL ? name : "", sizeof(app_name));
    if (host_uuid != NULL) {
        app_host = *host_uuid;
    } else {
        memset(&app_host, 0, sizeof(app_host));
    }
    app_id = id;
    app_set = true;
    if (changed) {
        // A different game: forget the old cover and redraw the card for this one
        cover_generation++;
        cover_requested = false;
        if (cover_ready && cover_data.data.texture != NULL) {
            SDL_DestroyTexture(cover_data.data.texture);
        }
        cover_ready = false;
        if (backdrop != NULL) {
            destroy_views();
            controller_hint_show();
        }
    }
}

void controller_hint_show() {
    if (hide_timer != NULL) {
        lv_timer_del(hide_timer);
        hide_timer = NULL;
    }
    if (backdrop != NULL) {
        return;
    }
    if (pill != NULL) {
        lv_obj_del(pill);
        pill = NULL;
    }
    // Full-screen dark backdrop hides whatever Moonlight screen is behind (launcher, "Connecting...")
    backdrop = lv_obj_create(lv_layer_sys());
    lv_obj_remove_style_all(backdrop);
    lv_obj_clear_flag(backdrop, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(backdrop, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(backdrop, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(backdrop, LV_OPA_COVER, 0);

    lv_obj_t *card = plain_box(backdrop);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x121212), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, LV_DPX(18), 0);
    lv_obj_set_style_pad_hor(card, LV_DPX(40), 0);
    lv_obj_set_style_pad_ver(card, LV_DPX(28), 0);
    lv_obj_set_style_pad_row(card, LV_DPX(10), 0);
    lv_obj_set_style_min_width(card, LV_DPX(420), 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_center(card);

    // Cover art (filled in when it has loaded)
    cover_img = lv_img_create(card);
    lv_obj_set_style_radius(cover_img, LV_DPX(10), 0);
    lv_obj_set_style_clip_corner(cover_img, true, 0);
    lv_obj_set_style_pad_bottom(cover_img, LV_DPX(8), 0);
    lv_obj_add_flag(cover_img, LV_OBJ_FLAG_HIDDEN);

    const char *name = current_name();
    if (name != NULL) {
        lv_obj_t *title = text(card, lv_theme_get_font_large(card), TITLE_COLOR, name);
        lv_obj_set_style_max_width(title, LV_DPX(600), 0);
        lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
    }

    // Status: spinner + "Connecting…"
    lv_obj_t *status_row = plain_box(card);
    lv_obj_set_flex_flow(status_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(status_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(status_row, LV_DPX(10), 0);
    status_spinner = lv_spinner_create(status_row, 1000, 60);
    lv_obj_set_size(status_spinner, LV_DPX(18), LV_DPX(18));
    lv_obj_set_style_arc_width(status_spinner, LV_DPX(3), LV_PART_MAIN);
    lv_obj_set_style_arc_width(status_spinner, LV_DPX(3), LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(status_spinner, lv_color_hex(0x2A2A2A), LV_PART_MAIN);
    lv_obj_set_style_arc_color(status_spinner, lv_color_hex(SUBTEXT_COLOR), LV_PART_INDICATOR);
    status_label = text(status_row, lv_theme_get_font_small(card), TEXT_COLOR, "");
    apply_status();

    controller_row(card, true);
    button_row(card);
    text(card, lv_theme_get_font_small(card), SUBTEXT_COLOR,
         "In game: L1 + R1 + Create + Options opens the menu and shortcuts");

    cover_attach();
    controller_hint_load_cover();
}

void controller_hint_set_status(const char *status) {
    SDL_strlcpy(status_text, status != NULL ? status : "", sizeof(status_text));
    apply_status();
}

static void destroy_views() {
    if (backdrop != NULL) {
        lv_obj_del(backdrop);
        backdrop = NULL;
    }
    if (pill != NULL) {
        lv_obj_del(pill);
        pill = NULL;
    }
    cover_img = NULL;
    status_label = NULL;
    status_spinner = NULL;
}

static void hide_cb(lv_timer_t *timer) {
    LV_UNUSED(timer);
    hide_timer = NULL;
    destroy_views();
}

void controller_hint_stream_started() {
    destroy_views();
    status_text[0] = '\0';
    // Small reminder at the bottom while the game starts
    pill = plain_box(lv_layer_sys());
    lv_obj_set_style_bg_color(pill, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(pill, LV_OPA_60, 0);
    lv_obj_set_style_radius(pill, LV_DPX(14), 0);
    lv_obj_set_style_pad_hor(pill, LV_DPX(16), 0);
    lv_obj_set_style_pad_ver(pill, LV_DPX(8), 0);
    lv_obj_set_style_pad_row(pill, LV_DPX(4), 0);
    lv_obj_set_flex_flow(pill, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(pill, LV_ALIGN_BOTTOM_MID, 0, -LV_DPX(24));
    controller_row(pill, false);
    button_row(pill);
    controller_hint_hide_after(PILL_SHOW_MS);
}

void controller_hint_hide_after(uint32_t delay_ms) {
    if (hide_timer != NULL) {
        lv_timer_del(hide_timer);
        hide_timer = NULL;
    }
    if (backdrop == NULL && pill == NULL) {
        return;
    }
    if (delay_ms == 0) {
        hide_cb(NULL);
        return;
    }
    hide_timer = lv_timer_create(hide_cb, delay_ms, NULL);
    lv_timer_set_repeat_count(hide_timer, 1);
}


/* ---- Cover art: loaded on a background thread, shown on the main thread ---- */

typedef struct {
    char *buf;
    size_t len;
} cover_buf_t;

typedef struct {
    char *url;
    char *path;
    int generation;
    SDL_Surface *result;
} cover_req_t;

static size_t cover_write(void *ptr, size_t size, size_t nmemb, void *userdata) {
    cover_buf_t *b = userdata;
    size_t n = size * nmemb;
    if (b->len + n > COVER_MAX_BYTES) {
        return 0;
    }
    char *grown = realloc(b->buf, b->len + n);
    if (grown == NULL) {
        return 0;
    }
    memcpy(grown + b->len, ptr, n);
    b->buf = grown;
    b->len += n;
    return n;
}

static void cover_attach() {
    if (!cover_ready || cover_img == NULL) {
        return;
    }
    lv_img_set_src(cover_img, &cover_dsc);
    lv_obj_clear_flag(cover_img, LV_OBJ_FLAG_HIDDEN);
}

/* Main thread: turn the scaled surface into a texture */
static void cover_loaded_main(void *data) {
    cover_req_t *req = data;
    SDL_Surface *surface = req->result;
    int generation = req->generation;
    free(req);
    lv_disp_t *disp = lv_disp_get_default();
    if (surface == NULL || disp == NULL || cover_ready || generation != cover_generation) {
        if (surface) {
            SDL_FreeSurface(surface);
        }
        return;
    }
    lv_draw_sdl_drv_param_t *param = disp->driver->user_data;
    memset(&cover_data, 0, sizeof(cover_data));
    memset(&cover_dsc, 0, sizeof(cover_dsc));
    cover_data.type = LV_SDL_IMG_TYPE_TEXTURE;
    cover_data.data.texture = SDL_CreateTextureFromSurface(param->renderer, surface);
    cover_dsc.header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
    cover_dsc.header.w = surface->w;
    cover_dsc.header.h = surface->h;
    cover_dsc.data_size = sizeof(lv_sdl_img_data_t);
    cover_dsc.data = (const uint8_t *) &cover_data;
    SDL_FreeSurface(surface);
    if (cover_data.data.texture == NULL) {
        return;
    }
    cover_ready = true;
    cover_attach();
}

static SDL_Surface *cover_scale(SDL_Surface *decoded) {
    SDL_Surface *result = NULL;
    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(decoded, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_FreeSurface(decoded);
    if (rgba != NULL) {
        float scale = SDL_min((float) LV_DPX(COVER_BOX_W) / (float) rgba->w,
                              (float) LV_DPX(COVER_BOX_H) / (float) rgba->h);
        int w = SDL_max(1, (int) (rgba->w * scale)), h = SDL_max(1, (int) (rgba->h * scale));
        result = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
        if (result != NULL) {
            SDL_SetSurfaceBlendMode(rgba, SDL_BLENDMODE_NONE);
            SDL_BlitScaled(rgba, NULL, result, NULL);
        }
        SDL_FreeSurface(rgba);
    }
    return result;
}

static SDL_Surface *cover_download(const char *url) {
    cover_buf_t b = {NULL, 0};
    SDL_Surface *result = NULL;
    CURL *curl = curl_easy_init();
    if (curl == NULL) {
        return NULL;
    }
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 10000L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cover_write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &b);
    CURLcode res = curl_easy_perform(curl);
    long code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK || code >= 400 || b.len == 0) {
        commons_log_warn("Hint", "Cover download failed (%s, HTTP %ld)", curl_easy_strerror(res), code);
    } else {
        SDL_Surface *decoded = IMG_Load_RW(SDL_RWFromConstMem(b.buf, (int) b.len), 1);
        if (decoded != NULL) {
            result = cover_scale(decoded);
        } else {
            commons_log_warn("Hint", "Cover decode failed: %s", IMG_GetError());
        }
    }
    free(b.buf);
    return result;
}

static int cover_worker(void *arg) {
    cover_req_t *req = arg;
    SDL_Surface *result = NULL;
    // The launcher's own cover cache first (same art as the tile), then the launch param URL
    if (req->path != NULL) {
        SDL_Surface *decoded = IMG_Load(req->path);
        if (decoded != NULL) {
            result = cover_scale(decoded);
        }
    }
    if (result == NULL && req->url != NULL) {
        result = cover_download(req->url);
    }
    free(req->url);
    free(req->path);
    req->url = NULL;
    req->path = NULL;
    req->result = result;
    if (result == NULL || global == NULL || !app_bus_post(global, cover_loaded_main, req)) {
        if (result) {
            SDL_FreeSurface(result);
        }
        free(req);
    }
    return 0;
}

void controller_hint_load_cover() {
    if (cover_requested || cover_ready) {
        return;
    }
    cover_req_t *req = calloc(1, sizeof(cover_req_t));
    req->generation = cover_generation;
    if (app_set && app_id != 0) {
        char *cache = path_cache();
        if (cache != NULL) {
            char basename[128];
            SDL_snprintf(basename, sizeof(basename), "%s_%d", (char *) &app_host, app_id);
            req->path = path_join(cache, basename);
            free(cache);
        }
    }
    // The launch param's cover only belongs to the game the app was launched for
    const app_launch_params_t *params = app_launch_params_current();
    if (params != NULL && params->cover_url != NULL && strncmp(params->cover_url, "http", 4) == 0) {
        const char *name = current_name();
        if (!app_set || (params->default_app_name != NULL && name != NULL &&
                         strcasecmp(params->default_app_name, name) == 0)) {
            req->url = strdup(params->cover_url);
        }
    }
    if (req->path == NULL && req->url == NULL) {
        free(req);
        return;
    }
    cover_requested = true;
    SDL_Thread *thread = SDL_CreateThread(cover_worker, "cover", req);
    if (thread != NULL) {
        SDL_DetachThread(thread);
    } else {
        free(req->url);
        free(req->path);
        free(req);
        cover_requested = false;
    }
}
