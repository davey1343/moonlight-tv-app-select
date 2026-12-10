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
#define APPS_MAX_BYTES (4 * 1024 * 1024)
#define LINE_MAX_LEN 512
#define NAME_MAX_LEN 256

static const char *type_ids[GAMEPAD_TYPE_COUNT] = {"default", "ds5", "ds4", "xbox", "xbox_one", "switch"};
static const char *type_names[GAMEPAD_TYPE_COUNT] = {
        "Default", "DualSense", "DualShock 4", "Xbox Series", "Xbox One", "Switch Pro"
};
/* Vibepollo's values for its "gamepad" setting (also what's stored on each app) */
static const char *type_vibepollo[GAMEPAD_TYPE_COUNT] = {
        "default", "vhf_ds5", "vhf_ds4", "vhf_xbox", "vhf_xbox_one", "vhf_switch"
};

typedef struct {
    char name[NAME_MAX_LEN];
    gamepad_type_t type;
} game_entry_t;

typedef struct {
    game_entry_t *items;
    int count;
} game_list_t;

static bool loaded = false;
static char *api_url = NULL, *api_token = NULL;
static gamepad_type_t default_type = GAMEPAD_TYPE_XBOX;
/* Last list read from Vibepollo (main thread only) */
static game_list_t cache = {NULL, 0};

/* ---- Settings (vibepollo.ini) ---- */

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

/* Accepts our ids (ds5) and Vibepollo's values (vhf_ds5) */
static gamepad_type_t type_from_value(const char *value) {
    if (value == NULL) { return GAMEPAD_TYPE_DEFAULT; }
    if (strncasecmp(value, "vhf_", 4) == 0) { value += 4; }
    for (int i = 0; i < GAMEPAD_TYPE_COUNT; i++) {
        if (strcasecmp(value, type_ids[i]) == 0) {
            return (gamepad_type_t) i;
        }
    }
    return GAMEPAD_TYPE_DEFAULT;
}

static void ensure_loaded() {
    if (loaded) { return; }
    loaded = true;
    char *path = conf_path("vibepollo.ini");
    FILE *f = path != NULL ? fopen(path, "r") : NULL;
    free(path);
    if (f != NULL) {
        char line[LINE_MAX_LEN];
        while (fgets(line, sizeof(line), f) != NULL) {
            char *l = trim(line);
            if (l[0] == '\0' || l[0] == '#' || l[0] == ';') { continue; }
            char *eq = strchr(l, '=');
            if (eq == NULL) { continue; }
            *eq = '\0';
            char *key = trim(l), *value = trim(eq + 1);
            if (strcasecmp(key, "url") == 0) {
                size_t n = strlen(value);
                while (n > 0 && value[n - 1] == '/') { value[--n] = '\0'; }
                free(api_url);
                api_url = strdup(value);
            } else if (strcasecmp(key, "token") == 0) {
                free(api_token);
                api_token = strdup(value);
            } else if (strcasecmp(key, "default") == 0) {
                gamepad_type_t t = type_from_value(value);
                if (t != GAMEPAD_TYPE_DEFAULT) { default_type = t; }
            }
        }
        fclose(f);
    }
    commons_log_info("Gamepad", "Vibepollo API %s", gamepad_type_api_configured() ? "configured" : "not configured");
}

const char *gamepad_type_name(gamepad_type_t type) {
    return type >= 0 && type < GAMEPAD_TYPE_COUNT ? type_names[type] : type_names[0];
}

static gamepad_type_t list_get(const game_list_t *list, const char *app_name) {
    if (app_name == NULL) { return GAMEPAD_TYPE_DEFAULT; }
    for (int i = 0; i < list->count; i++) {
        if (strcasecmp(list->items[i].name, app_name) == 0) {
            return list->items[i].type;
        }
    }
    return GAMEPAD_TYPE_DEFAULT;
}

gamepad_type_t gamepad_type_get(const char *app_name) {
    return list_get(&cache, app_name);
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

/* ---- A very small JSON reader, enough for Vibepollo's replies ---- */

static const char *js_ws(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { p++; }
    return p;
}

/* p at '"'; returns just after the closing quote, or NULL */
static const char *js_skip_string(const char *p) {
    p++;
    while (*p != '\0' && *p != '"') {
        if (*p == '\\' && p[1] != '\0') {
            p += 2;
        } else {
            p++;
        }
    }
    return *p == '"' ? p + 1 : NULL;
}

/* Returns just after the value starting at p, or NULL */
static const char *js_skip_value(const char *p) {
    p = js_ws(p);
    if (*p == '"') {
        return js_skip_string(p);
    }
    if (*p == '{' || *p == '[') {
        int depth = 0;
        while (*p != '\0') {
            if (*p == '"') {
                p = js_skip_string(p);
                if (p == NULL) { return NULL; }
                continue;
            }
            if (*p == '{' || *p == '[') {
                depth++;
            } else if (*p == '}' || *p == ']') {
                if (--depth == 0) { return p + 1; }
            }
            p++;
        }
        return NULL;
    }
    const char *start = p;
    while (*p != '\0' && *p != ',' && *p != '}' && *p != ']' && *p != ' ' && *p != '\n' && *p != '\r' &&
           *p != '\t') {
        p++;
    }
    return p != start ? p : NULL;
}

static size_t utf8_put(char *out, unsigned int cp) {
    if (cp < 0x80) {
        out[0] = (char) cp;
        return 1;
    } else if (cp < 0x800) {
        out[0] = (char) (0xC0 | (cp >> 6));
        out[1] = (char) (0x80 | (cp & 0x3F));
        return 2;
    } else if (cp < 0x10000) {
        out[0] = (char) (0xE0 | (cp >> 12));
        out[1] = (char) (0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char) (0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char) (0xF0 | (cp >> 18));
    out[1] = (char) (0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char) (0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char) (0x80 | (cp & 0x3F));
    return 4;
}

/* Decodes the string at p (at '"') into out; false if it isn't a string */
static bool js_string(const char *p, char *out, size_t out_len) {
    if (*p != '"' || out_len == 0) { return false; }
    p++;
    size_t n = 0;
    while (*p != '\0' && *p != '"') {
        char tmp[4];
        size_t len = 1;
        if (*p == '\\') {
            p++;
            switch (*p) {
                case 'n': tmp[0] = '\n'; break;
                case 't': tmp[0] = '\t'; break;
                case 'r': tmp[0] = '\r'; break;
                case 'b': tmp[0] = '\b'; break;
                case 'f': tmp[0] = '\f'; break;
                case 'u': {
                    unsigned int cp = 0;
                    if (sscanf(p + 1, "%4x", &cp) != 1) { return false; }
                    p += 4;
                    if (cp >= 0xD800 && cp < 0xDC00 && p[1] == '\\' && p[2] == 'u') {
                        unsigned int lo = 0;
                        if (sscanf(p + 3, "%4x", &lo) == 1 && lo >= 0xDC00 && lo < 0xE000) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            p += 6;
                        }
                    }
                    len = utf8_put(tmp, cp);
                    break;
                }
                case '\0':
                    return false;
                default:
                    tmp[0] = *p;
                    break;
            }
            p++;
        } else {
            tmp[0] = *p++;
        }
        if (n + len < out_len) {
            memcpy(out + n, tmp, len);
            n += len;
        }
    }
    out[n] = '\0';
    return *p == '"';
}

/*
 * Next "key": value member of an object. *pp points just after '{' or after the previous member.
 * Gives the member's start (at its key), the key, and the value's span.
 */
static bool js_member(const char **pp, const char **member_start, char *key, size_t key_len,
                      const char **value_start, const char **value_end) {
    const char *p = js_ws(*pp);
    if (*p == ',') { p = js_ws(p + 1); }
    if (*p != '"') { return false; }
    *member_start = p;
    if (!js_string(p, key, key_len)) { return false; }
    p = js_skip_string(p);
    if (p == NULL) { return false; }
    p = js_ws(p);
    if (*p != ':') { return false; }
    p = js_ws(p + 1);
    *value_start = p;
    p = js_skip_value(p);
    if (p == NULL) { return false; }
    *value_end = p;
    *pp = p;
    return true;
}

/* Calls fn for each element of the "apps" array in a /api/apps reply (fn returns false to stop) */
typedef bool (*app_fn)(const char *obj_start, const char *obj_end, void *userdata);

static void js_each_app(const char *json, app_fn fn, void *userdata) {
    const char *p = js_ws(json);
    if (*p != '{') { return; }
    p++;
    const char *ms, *vs, *ve;
    char key[64];
    while (js_member(&p, &ms, key, sizeof(key), &vs, &ve)) {
        if (strcmp(key, "apps") != 0 || *vs != '[') { continue; }
        const char *q = vs + 1;
        while (true) {
            q = js_ws(q);
            if (*q == ',') { q = js_ws(q + 1); }
            if (*q == ']' || *q == '\0') { break; }
            const char *end = js_skip_value(q);
            if (end == NULL) { break; }
            if (*q == '{' && !fn(q, end, userdata)) { return; }
            q = end;
        }
        return;
    }
}

/* name and gamepad of one app object */
static void app_fields(const char *obj_start, char *name, size_t name_len, char *pad, size_t pad_len) {
    name[0] = '\0';
    pad[0] = '\0';
    const char *p = obj_start + 1, *ms, *vs, *ve;
    char key[64];
    while (js_member(&p, &ms, key, sizeof(key), &vs, &ve)) {
        if (strcmp(key, "name") == 0) {
            js_string(vs, name, name_len);
        } else if (strcmp(key, "gamepad") == 0) {
            js_string(vs, pad, pad_len);
        }
    }
}

/* ---- HTTP ---- */

typedef struct {
    char *buf;
    size_t len;
} dyn_buf_t;

static size_t dyn_write(void *ptr, size_t size, size_t nmemb, void *userdata) {
    dyn_buf_t *b = userdata;
    size_t n = size * nmemb;
    if (b->len + n + 1 > APPS_MAX_BYTES) { return 0; }
    char *grown = realloc(b->buf, b->len + n + 1);
    if (grown == NULL) { return 0; }
    memcpy(grown + b->len, ptr, n);
    b->buf = grown;
    b->len += n;
    b->buf[b->len] = '\0';
    return n;
}

typedef struct {
    char *url, *token;
} api_t;

/* method NULL = GET. Returns the body (caller frees) or NULL; *code gets the HTTP status */
static char *api_call(const api_t *api, const char *method, const char *path, const char *csrf, const char *body,
                      long *code) {
    *code = 0;
    CURL *curl = curl_easy_init();
    if (curl == NULL) { return NULL; }
    dyn_buf_t out = {NULL, 0};
    char full[512], auth[512], csrf_header[300];
    SDL_snprintf(full, sizeof(full), "%s%s", api->url, path);
    SDL_snprintf(auth, sizeof(auth), "Authorization: Bearer %s", api->token);
    struct curl_slist *headers = curl_slist_append(NULL, auth);
    if (csrf != NULL) {
        SDL_snprintf(csrf_header, sizeof(csrf_header), "X-CSRF-Token: %s", csrf);
        headers = curl_slist_append(headers, csrf_header);
    }
    if (body != NULL) {
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body);
    }
    if (method != NULL) {
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method);
    }
    curl_easy_setopt(curl, CURLOPT_URL, full);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, API_TIMEOUT_MS);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, API_TIMEOUT_MS);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    // Vibepollo on the home network uses its own self-signed certificate
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, dyn_write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &out);
    CURLcode res = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, code);
    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);
    if (res != CURLE_OK) {
        commons_log_warn("Gamepad", "%s %s failed: %s", method ? method : "GET", path, curl_easy_strerror(res));
        free(out.buf);
        return NULL;
    }
    if (out.buf == NULL) {
        out.buf = strdup("");
    }
    return out.buf;
}

/* Vibepollo wants a CSRF token on every change, even with an API token */
static bool api_csrf(const api_t *api, char *out, size_t out_len) {
    long code;
    char *reply = api_call(api, NULL, "/api/csrf-token", NULL, NULL, &code);
    bool ok = false;
    if (reply != NULL && code == 200) {
        const char *p = js_ws(reply);
        if (*p == '{') {
            p++;
            const char *ms, *vs, *ve;
            char key[64];
            while (js_member(&p, &ms, key, sizeof(key), &vs, &ve)) {
                if (strcmp(key, "csrf_token") == 0) {
                    ok = js_string(vs, out, out_len) && out[0] != '\0';
                    break;
                }
            }
        }
    }
    free(reply);
    return ok;
}

static bool collect_app(const char *obj_start, const char *obj_end, void *userdata) {
    (void) obj_end;
    game_list_t *list = userdata;
    char name[NAME_MAX_LEN], pad[64];
    app_fields(obj_start, name, sizeof(name), pad, sizeof(pad));
    if (name[0] == '\0') { return true; }
    game_entry_t *grown = realloc(list->items, sizeof(game_entry_t) * (list->count + 1));
    if (grown == NULL) { return false; }
    list->items = grown;
    SDL_strlcpy(list->items[list->count].name, name, NAME_MAX_LEN);
    list->items[list->count].type = type_from_value(pad);
    list->count++;
    return true;
}

/* GET /api/apps; returns the raw reply (caller frees) and fills list */
static char *api_apps(const api_t *api, game_list_t *list) {
    long code;
    char *reply = api_call(api, NULL, "/api/apps", NULL, NULL, &code);
    if (reply == NULL || code != 200) {
        commons_log_warn("Gamepad", "Reading apps from Vibepollo failed (HTTP %ld)", code);
        free(reply);
        return NULL;
    }
    js_each_app(reply, collect_app, list);
    return reply;
}

/* ---- Background jobs ---- */

typedef enum {
    JOB_REFRESH,
    JOB_APPLY,
    JOB_SET,
} job_kind_t;

typedef struct {
    job_kind_t kind;
    api_t api;
    char name[NAME_MAX_LEN];
    gamepad_type_t type;        // JOB_SET: the new type
    gamepad_type_t default_type;
    gamepad_type_done_cb cb;
    void *userdata;
    bool ok;
    bool have_list;
    game_list_t list;
} job_t;

static void job_free(job_t *job) {
    free(job->api.url);
    free(job->api.token);
    free(job->list.items);
    free(job);
}

static void job_done_main(void *data) {
    job_t *job = data;
    if (job->have_list) {
        // The newest list from Vibepollo replaces ours
        free(cache.items);
        cache = job->list;
        job->list.items = NULL;
        job->list.count = 0;
    }
    if (job->cb != NULL) {
        job->cb(job->ok, job->userdata);
    }
    job_free(job);
}

typedef struct {
    const char *name;
    const char *start, *end;
} find_app_t;

static bool find_app(const char *obj_start, const char *obj_end, void *userdata) {
    find_app_t *find = userdata;
    char name[NAME_MAX_LEN], pad[64];
    app_fields(obj_start, name, sizeof(name), pad, sizeof(pad));
    if (strcasecmp(name, find->name) == 0) {
        find->start = obj_start;
        find->end = obj_end;
        return false;
    }
    return true;
}

/* The app object with "gamepad" set (and Vibepollo's own "index"/"id" left out), ready to POST */
static char *app_with_gamepad(const char *obj_start, const char *obj_end, const char *value) {
    size_t cap = (size_t) (obj_end - obj_start) + strlen(value) + 32;
    char *out = malloc(cap);
    if (out == NULL) { return NULL; }
    size_t n = 0;
    out[n++] = '{';
    const char *p = obj_start + 1, *ms, *vs, *ve;
    char key[64];
    bool first = true;
    while (p < obj_end && js_member(&p, &ms, key, sizeof(key), &vs, &ve)) {
        if (strcmp(key, "gamepad") == 0 || strcmp(key, "index") == 0 || strcmp(key, "id") == 0) {
            continue;
        }
        if (!first) { out[n++] = ','; }
        first = false;
        memcpy(out + n, ms, (size_t) (ve - ms));
        n += (size_t) (ve - ms);
    }
    sprintf(out + n, "%s\"gamepad\":\"%s\"}", first ? "" : ",", value);
    return out;
}

static void job_apply(job_t *job, bool have_apps) {
    // The game's own type from Vibepollo (just read), else the default
    gamepad_type_t type = have_apps ? list_get(&job->list, job->name) : GAMEPAD_TYPE_DEFAULT;
    if (type == GAMEPAD_TYPE_DEFAULT) { type = job->default_type; }
    char csrf[256];
    if (!api_csrf(&job->api, csrf, sizeof(csrf))) { return; }
    char body[128];
    SDL_snprintf(body, sizeof(body), "{\"gamepad\":\"%s\"}", type_vibepollo[type]);
    long code;
    char *reply = api_call(&job->api, "PATCH", "/api/config", csrf, body, &code);
    job->ok = reply != NULL && code >= 200 && code < 300;
    if (job->ok) {
        commons_log_info("Gamepad", "Vibepollo controller set to %s for %s", type_vibepollo[type], job->name);
    } else {
        commons_log_warn("Gamepad", "Setting controller failed (HTTP %ld): %s", code, reply ? reply : "");
    }
    free(reply);
}

static void job_set(job_t *job, const char *apps) {
    find_app_t find = {job->name, NULL, NULL};
    js_each_app(apps, find_app, &find);
    if (find.start == NULL) {
        commons_log_warn("Gamepad", "%s isn't an app in Vibepollo", job->name);
        return;
    }
    char *body = app_with_gamepad(find.start, find.end, type_vibepollo[job->type]);
    char csrf[256];
    if (body != NULL && api_csrf(&job->api, csrf, sizeof(csrf))) {
        long code;
        char *reply = api_call(&job->api, "POST", "/api/apps", csrf, body, &code);
        job->ok = reply != NULL && code >= 200 && code < 300;
        if (job->ok) {
            commons_log_info("Gamepad", "Saved %s for %s in Vibepollo", type_vibepollo[job->type], job->name);
            // The list we just read should show the change too
            for (int i = 0; i < job->list.count; i++) {
                if (strcasecmp(job->list.items[i].name, job->name) == 0) {
                    job->list.items[i].type = job->type;
                }
            }
        } else {
            commons_log_warn("Gamepad", "Saving to Vibepollo failed (HTTP %ld): %s", code, reply ? reply : "");
        }
        free(reply);
    }
    free(body);
}

static int job_worker(void *arg) {
    job_t *job = arg;
    char *apps = api_apps(&job->api, &job->list);
    job->have_list = apps != NULL;
    switch (job->kind) {
        case JOB_REFRESH:
            job->ok = apps != NULL;
            break;
        case JOB_APPLY:
            job_apply(job, apps != NULL);
            break;
        case JOB_SET:
            if (apps != NULL) {
                job_set(job, apps);
            }
            break;
    }
    if (job->kind == JOB_SET && !job->ok) {
        // Keep showing what the user picked; the next refresh shows what Vibepollo really has
        job->have_list = false;
    }
    free(apps);
    if (global == NULL || !app_bus_post(global, job_done_main, job)) {
        job_free(job);
    }
    return 0;
}

static void job_start(job_kind_t kind, const char *app_name, gamepad_type_t type, gamepad_type_done_cb cb,
                      void *userdata) {
    if (!gamepad_type_api_configured()) {
        if (cb != NULL) { cb(false, userdata); }
        return;
    }
    job_t *job = calloc(1, sizeof(job_t));
    job->kind = kind;
    job->api.url = strdup(api_url);
    job->api.token = strdup(api_token);
    SDL_strlcpy(job->name, app_name != NULL ? app_name : "", sizeof(job->name));
    job->type = type;
    job->default_type = default_type;
    job->cb = cb;
    job->userdata = userdata;
    SDL_Thread *thread = SDL_CreateThread(job_worker, "gamepad", job);
    if (thread == NULL) {
        job->ok = false;
        job_done_main(job);
        return;
    }
    SDL_DetachThread(thread);
}

void gamepad_type_refresh(gamepad_type_done_cb cb, void *userdata) {
    job_start(JOB_REFRESH, NULL, GAMEPAD_TYPE_DEFAULT, cb, userdata);
}

void gamepad_type_apply(const char *app_name, gamepad_type_done_cb cb, void *userdata) {
    job_start(JOB_APPLY, app_name, GAMEPAD_TYPE_DEFAULT, cb, userdata);
}

void gamepad_type_set(const char *app_name, gamepad_type_t type) {
    if (app_name == NULL || type < 0 || type >= GAMEPAD_TYPE_COUNT) { return; }
    // Show it straight away
    bool found = false;
    for (int i = 0; i < cache.count; i++) {
        if (strcasecmp(cache.items[i].name, app_name) == 0) {
            cache.items[i].type = type;
            found = true;
        }
    }
    if (!found) {
        game_entry_t *grown = realloc(cache.items, sizeof(game_entry_t) * (cache.count + 1));
        if (grown != NULL) {
            cache.items = grown;
            SDL_strlcpy(cache.items[cache.count].name, app_name, NAME_MAX_LEN);
            cache.items[cache.count].type = type;
            cache.count++;
        }
    }
    job_start(JOB_SET, app_name, type, NULL, NULL);
}
