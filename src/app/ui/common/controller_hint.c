#include "controller_hint.h"

#include <string.h>
#include <strings.h>

#include "app_launch.h"

/* Dim colours: the TVs are OLEDs, so keep it low-key */
#define HINT_TEXT_COLOR 0x9A9A9A
#define HINT_SUBTEXT_COLOR 0x6E6E6E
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

static lv_obj_t *hint_obj = NULL;
static lv_timer_t *hide_timer = NULL;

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

void controller_hint_show() {
    if (hide_timer != NULL) {
        lv_timer_del(hide_timer);
        hide_timer = NULL;
    }
    if (hint_obj != NULL) {
        return;
    }
    hint_button_t button = hint_button();
    if (button == HINT_BUTTON_NONE) {
        return;
    }
    lv_obj_t *pill = lv_obj_create(lv_layer_sys());
    lv_obj_remove_style_all(pill);
    lv_obj_clear_flag(pill, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(pill, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(pill, LV_OPA_60, 0);
    lv_obj_set_style_radius(pill, LV_DPX(14), 0);
    lv_obj_set_style_pad_hor(pill, LV_DPX(16), 0);
    lv_obj_set_style_pad_ver(pill, LV_DPX(8), 0);
    lv_obj_set_style_pad_row(pill, LV_DPX(2), 0);
    lv_obj_set_flex_flow(pill, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(pill, LV_ALIGN_BOTTOM_MID, 0, -LV_DPX(24));

    lv_obj_t *row = lv_obj_create(pill);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, LV_DPX(8), 0);

    lv_obj_t *press = lv_label_create(row);
    lv_obj_set_style_text_font(press, lv_theme_get_font_small(pill), 0);
    lv_obj_set_style_text_color(press, lv_color_hex(HINT_TEXT_COLOR), 0);
    lv_label_set_text_static(press, "Press");
    shape_create(row, button);
    lv_obj_t *rest = lv_label_create(row);
    lv_obj_set_style_text_font(rest, lv_theme_get_font_small(pill), 0);
    lv_obj_set_style_text_color(rest, lv_color_hex(HINT_TEXT_COLOR), 0);
    lv_label_set_text_fmt(rest, "%s to switch your controller to this TV", button_name(button));

    lv_obj_t *menu = lv_label_create(pill);
    lv_obj_set_style_text_font(menu, lv_theme_get_font_small(pill), 0);
    lv_obj_set_style_text_color(menu, lv_color_hex(HINT_SUBTEXT_COLOR), 0);
    lv_label_set_text_static(menu, "In game: L1 + R1 + Create + Options opens the menu and shortcuts");

    hint_obj = pill;
}

static void hide_cb(lv_timer_t *timer) {
    LV_UNUSED(timer);
    hide_timer = NULL;
    if (hint_obj != NULL) {
        lv_obj_del(hint_obj);
        hint_obj = NULL;
    }
}

void controller_hint_hide_after(uint32_t delay_ms) {
    if (hint_obj == NULL) {
        return;
    }
    if (hide_timer != NULL) {
        lv_timer_del(hide_timer);
        hide_timer = NULL;
    }
    if (delay_ms == 0) {
        hide_cb(NULL);
        return;
    }
    hide_timer = lv_timer_create(hide_cb, delay_ms, NULL);
    lv_timer_set_repeat_count(hide_timer, 1);
}
