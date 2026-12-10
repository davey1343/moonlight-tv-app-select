#include "gamepad_type.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include <SDL.h>
#include <curl/curl.h>

#include "app.h"
#include "res.h"
#include "lv_sdl_img.h"
#include "util/bus.h"
#include "util/path.h"
#include "logging.h"

#define API_TIMEOUT_MS 4000L
#define MAX_GAMES 512
#define LINE_MAX_LEN 512

static const char *type_ids[GAMEPAD_TYPE_COUNT] = {"default", "ds5", "ds4", "xbox", "xbox_one", "switch"};
static const char *type_names[GAMEPAD_TYPE_COUNT] = {
        "Default", "DualSense", "DualShock 4", "Xbox Series", "Xbox One", "Switch Pro"
};
/* Vibepollo's values for its "gamepad" setting */
static const char *type_vibepollo[GAMEPAD_TYPE_COUNT] = {
        NULL, "vhf_ds5", "vhf_ds4", "vhf_xbox", "vhf_xbox_one", "vhf_switch"
};

typedef struct {
    char *name;
    gamepad_type_t type;
} game_entry_t;

static bool loaded = false;
static char *api_url = NULL, *api_token = NULL;
static gamepad_type_t default_type = GAMEPAD_TYPE_XBOX;
static game_entry_t games[MAX_GAMES];
static int games_count = 0;

static char *conf_path(const char *name) {
    if (global == NULL || global->settings.conf_dir == NULL) {
        return NULL;
    }
    return path_join(global->settings.conf_dir, name);
}

static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') { s++; }
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[--n] = '\0';
    }
    return s;
}

static gamepad_type_t type_from_id(const char *id) {
    for (int i = 0; i < GAMEPAD_TYPE_COUNT; i++) {
        if (strcasecmp(id, type_ids[i]) == 0) {
            return (gamepad_type_t) i;
        }
    }
    return GAMEPAD_TYPE_DEFAULT;
}

/* Calls fn(key, value) for every key=value line. Splits at the LAST '=' (game names may contain '=') */
static void read_ini(const char *name, bool split_last, void (*fn)(char *key, char *value)) {
    char *path = conf_path(name);
    if (path == NULL) { return; }
    FILE *f = fopen(path, "r");
    free(path);
    if (f == NULL) { return; }
    char line[LINE_MAX_LEN];
    while (fgets(line, sizeof(line), f) != NULL) {
        char *l = trim(line);
        if (l[0] == '\0' || l[0] == '#' || l[0] == ';') { continue; }
        char *eq = split_last ? strrchr(l, '=') : strchr(l, '=');
        if (eq == NULL) { continue; }
        *eq = '\0';
        fn(trim(l), trim(eq + 1));
    }
    fclose(f);
}

static void settings_line(char *key, char *value) {
    if (strcasecmp(key, "url") == 0) {
        free(api_url);
        size_t n = strlen(value);
        while (n > 0 && value[n - 1] == '/') { value[--n] = '\0'; }
        api_url = strdup(value);
    } else if (strcasecmp(key, "token") == 0) {
        free(api_token);
        api_token = strdup(value);
    } else if (strcasecmp(key, "default") == 0) {
        gamepad_type_t t = type_from_id(value);
        if (t != GAMEPAD_TYPE_DEFAULT) { default_type = t; }
    }
}

static void game_line(char *key, char *value) {
    gamepad_type_t t = type_from_id(value);
    if (t == GAMEPAD_TYPE_DEFAULT || games_count >= MAX_GAMES || key[0] == '\0') { return; }
    games[games_count].name = strdup(key);
    games[games_count].type = t;
    games_count++;
}

static void ensure_loaded() {
    if (loaded) { return; }
    loaded = true;
    read_ini("vibepollo.ini", false, settings_line);
    read_ini("controller-types.ini", true, game_line);
    commons_log_info("Gamepad", "Loaded %d per-game controller types, API %s", games_count,
                     gamepad_type_api_configured() ? "configured" : "not configured");
}

static void save_games() {
    char *path = conf_path("controller-types.ini");
    if (path == NULL) { return; }
    FILE *f = fopen(path, "w");
    free(path);
    if (f == NULL) {
        commons_log_warn("Gamepad", "Can't save controller types");
        return;
    }
    fputs("# Per-game controller type for Vibepollo: <game name>=default|ds5|ds4|xbox|xbox_one|switch\n", f);
    for (int i = 0; i < games_count; i++) {
        fprintf(f, "%s=%s\n", games[i].name, type_ids[games[i].type]);
    }
    fclose(f);
}

const char *gamepad_type_id(gamepad_type_t type) {
    return type >= 0 && type < GAMEPAD_TYPE_COUNT ? type_ids[type] : type_ids[0];
}

const char *gamepad_type_name(gamepad_type_t type) {
    return type >= 0 && type < GAMEPAD_TYPE_COUNT ? type_names[type] : type_names[0];
}

gamepad_type_t gamepad_type_get(const char *app_name) {
    ensure_loaded();
    if (app_name == NULL) { return GAMEPAD_TYPE_DEFAULT; }
    for (int i = 0; i < games_count; i++) {
        if (strcasecmp(games[i].name, app_name) == 0) {
            return games[i].type;
        }
    }
    return GAMEPAD_TYPE_DEFAULT;
}

void gamepad_type_set(const char *app_name, gamepad_type_t type) {
    ensure_loaded();
    if (app_name == NULL || strchr(app_name, '\n') != NULL) { return; }
    for (int i = 0; i < games_count; i++) {
        if (strcasecmp(games[i].name, app_name) == 0) {
            if (type == GAMEPAD_TYPE_DEFAULT) {
                free(games[i].name);
                games[i] = games[--games_count];
            } else {
                games[i].type = type;
            }
            save_games();
            return;
        }
    }
    if (type == GAMEPAD_TYPE_DEFAULT || games_count >= MAX_GAMES) { return; }
    games[games_count].name = strdup(app_name);
    games[games_count].type = type;
    games_count++;
    save_games();
}

gamepad_type_t gamepad_type_default() {
    ensure_loaded();
    return default_type;
}

gamepad_type_t gamepad_type_effective(const char *app_name) {
    gamepad_type_t t = gamepad_type_get(app_name);
    return t != GAMEPAD_TYPE_DEFAULT ? t : gamepad_type_default();
}

bool gamepad_type_api_configured() {
    ensure_loaded();
    return api_url != NULL && api_url[0] != '\0' && api_token != NULL && api_token[0] != '\0';
}

/* ---- Badges ---- */

static lv_sdl_img_data_t badge_data[2][GAMEPAD_TYPE_COUNT];
static lv_img_dsc_t badge_dsc[2][GAMEPAD_TYPE_COUNT];
static bool badge_ready[2][GAMEPAD_TYPE_COUNT];
static char *badge_paths[GAMEPAD_TYPE_COUNT];

const lv_img_dsc_t *gamepad_type_badge(gamepad_type_t type, bool large) {
    if (type <= GAMEPAD_TYPE_DEFAULT || type >= GAMEPAD_TYPE_COUNT) { return NULL; }
    int s = large ? 1 : 0;
    if (!badge_ready[s][type]) {
        static const lv_sdl_img_data_t *builtin[GAMEPAD_TYPE_COUNT] = {
                NULL, &lv_sdl_img_data_pad_ds5, &lv_sdl_img_data_pad_ds4, &lv_sdl_img_data_pad_xbox,
                &lv_sdl_img_data_pad_xbox_one, &lv_sdl_img_data_pad_switch,
        };
        badge_data[s][type] = *builtin[type];
        // Your own image, if there is one: <config>/badges/pad_<type>.png
        if (badge_paths[type] == NULL) {
            char name[64];
            SDL_snprintf(name, sizeof(name), "badges/pad_%s.png", type_ids[type]);
            char *path = conf_path(name);
            struct stat st;
            if (path != NULL && stat(path, &st) == 0 && st.st_size > 0) {
                badge_paths[type] = path;
            } else {
                free(path);
                badge_paths[type] = (char *) "";
            }
        }
        if (badge_paths[type][0] != '\0') {
            badge_data[s][type].type = LV_SDL_IMG_TYPE_PATH;
            badge_data[s][type].data.path = badge_paths[type];
            badge_data[s][type].data_len = 0;
        }
        lv_img_dsc_t *dsc = &badge_dsc[s][type];
        memset(dsc, 0, sizeof(*dsc));
        dsc->header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
        dsc->header.w = large ? LV_DPX(54) : LV_DPX(33);
        dsc->header.h = large ? LV_DPX(36) : LV_DPX(22);
        dsc->data_size = sizeof(lv_sdl_img_data_t);
        dsc->data = (const uint8_t *) &badge_data[s][type];
        badge_ready[s][type] = true;
    }
    return &badge_dsc[s][type];
}

/* ---- Vibepollo API ---- */

typedef struct {
    char *url, *token, *value, *app_name;
    gamepad_type_apply_cb cb;
    void *userdata;
    bool ok;
} apply_req_t;

typedef struct {
    char buf[1024];
    size_t len;
} small_buf_t;

static size_t small_write(void *ptr, size_t size, size_t nmemb, void *userdata) {
    small_buf_t *b = userdata;
    size_t n = size * nmemb;
    size_t room = sizeof(b->buf) - 1 - b->len;
    size_t copy = n < room ? n : room;
    memcpy(b->buf + b->len, ptr, copy);
    b->len += copy;
    b->buf[b->len] = '\0';
    return n;
}

static CURL *api_curl(const char *url, const char *path, small_buf_t *out) {
    CURL *curl = curl_easy_init();
    if (curl == NULL) { return NULL; }
    char full[512];
    SDL_snprintf(full, sizeof(full), "%s%s", url, path);
    curl_easy_setopt(curl, CURLOPT_URL, full);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, API_TIMEOUT_MS);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, API_TIMEOUT_MS);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    // Vibepollo on the home network uses its own self-signed certificate
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, small_write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, out);
    return curl;
}

/* Pulls "key":"value" out of a small JSON reply */
static bool json_string(const char *json, const char *key, char *out, size_t out_len) {
    char pattern[64];
    SDL_snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char *p = strstr(json, pattern);
    if (p == NULL) { return false; }
    p = strchr(p + strlen(pattern), ':');
    if (p == NULL) { return false; }
    p = strchr(p, '"');
    if (p == NULL) { return false; }
    p++;
    size_t n = 0;
    while (*p != '\0' && *p != '"' && n + 1 < out_len) {
        out[n++] = *p++;
    }
    out[n] = '\0';
    return *p == '"' && n > 0;
}

static void apply_done_main(void *data) {
    apply_req_t *req = data;
    if (req->cb != NULL) {
        req->cb(req->ok, req->userdata);
    }
    free(req->url);
    free(req->token);
    free(req->value);
    free(req->app_name);
    free(req);
}

static int apply_worker(void *arg) {
    apply_req_t *req = arg;
    char auth[512];
    SDL_snprintf(auth, sizeof(auth), "Authorization: Bearer %s", req->token);

    // 1. CSRF token (Vibepollo wants one on every change, even with an API token)
    small_buf_t reply = {.len = 0};
    reply.buf[0] = '\0';
    char csrf[256] = "";
    CURL *curl = api_curl(req->url, "/api/csrf-token", &reply);
    if (curl != NULL) {
        struct curl_slist *headers = curl_slist_append(NULL, auth);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        CURLcode res = curl_easy_perform(curl);
        long code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (res != CURLE_OK || code != 200 || !json_string(reply.buf, "csrf_token", csrf, sizeof(csrf))) {
            commons_log_warn("Gamepad", "CSRF token request failed (%s, HTTP %ld)", curl_easy_strerror(res), code);
            csrf[0] = '\0';
        }
    }

    // 2. Set the controller type
    if (csrf[0] != '\0') {
        reply.len = 0;
        reply.buf[0] = '\0';
        curl = api_curl(req->url, "/api/config", &reply);
        if (curl != NULL) {
            char csrf_header[300], body[128];
            SDL_snprintf(csrf_header, sizeof(csrf_header), "X-CSRF-Token: %s", csrf);
            SDL_snprintf(body, sizeof(body), "{\"gamepad\":\"%s\"}", req->value);
            struct curl_slist *headers = curl_slist_append(NULL, auth);
            headers = curl_slist_append(headers, csrf_header);
            headers = curl_slist_append(headers, "Content-Type: application/json");
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PATCH");
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body);
            CURLcode res = curl_easy_perform(curl);
            long code = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
            curl_easy_cleanup(curl);
            curl_slist_free_all(headers);
            req->ok = res == CURLE_OK && code >= 200 && code < 300;
            if (req->ok) {
                commons_log_info("Gamepad", "Vibepollo controller set to %s for %s", req->value, req->app_name);
            } else {
                commons_log_warn("Gamepad", "Setting controller failed (%s, HTTP %ld): %s",
                                 curl_easy_strerror(res), code, reply.buf);
            }
        }
    }

    if (global == NULL || !app_bus_post(global, apply_done_main, req)) {
        free(req->url);
        free(req->token);
        free(req->value);
        free(req->app_name);
        free(req);
    }
    return 0;
}

void gamepad_type_apply(const char *app_name, gamepad_type_apply_cb cb, void *userdata) {
    if (!gamepad_type_api_configured()) {
        if (cb != NULL) { cb(false, userdata); }
        return;
    }
    gamepad_type_t type = gamepad_type_effective(app_name);
    apply_req_t *req = calloc(1, sizeof(apply_req_t));
    req->url = strdup(api_url);
    req->token = strdup(api_token);
    req->value = strdup(type_vibepollo[type]);
    req->app_name = strdup(app_name != NULL ? app_name : "");
    req->cb = cb;
    req->userdata = userdata;
    SDL_Thread *thread = SDL_CreateThread(apply_worker, "gamepad", req);
    if (thread == NULL) {
        req->ok = false;
        apply_done_main(req);
        return;
    }
    SDL_DetachThread(thread);
}
