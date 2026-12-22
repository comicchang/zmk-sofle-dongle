/*
 * SPDX-License-Identifier: MIT
 *
 * Minimal nice!view peripheral status screen for Eyelash Sofle Dongle:
 * keeps the top local battery bar (+ charging) and split connection icon,
 * and leaves the rest of the display cleanly blank (no mountain/balloon art).
 */

#include <string.h>

#include <lvgl.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#endif

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define CANVAS_SIZE 68
#define CANVAS_COLOR_FORMAT LV_COLOR_FORMAT_L8
#define CANVAS_BUF_SIZE                                                                            \
    LV_CANVAS_BUF_SIZE(CANVAS_SIZE, CANVAS_SIZE, LV_COLOR_FORMAT_GET_BPP(CANVAS_COLOR_FORMAT),     \
                       LV_DRAW_BUF_STRIDE_ALIGN)

#define LVGL_BACKGROUND                                                                            \
    IS_ENABLED(CONFIG_NICE_VIEW_WIDGET_INVERTED) ? lv_color_black() : lv_color_white()
#define LVGL_FOREGROUND                                                                            \
    IS_ENABLED(CONFIG_NICE_VIEW_WIDGET_INVERTED) ? lv_color_white() : lv_color_black()

struct minimal_state {
    uint8_t battery;
    bool charging;
    bool connected;
};

struct battery_evt_state {
    uint8_t level;
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    bool usb_present;
#endif
};

struct split_evt_state {
    bool connected;
};

struct minimal_widget {
    lv_obj_t *obj;
    uint8_t cbuf[CANVAS_BUF_SIZE];
    struct minimal_state state;
};

static struct minimal_widget status_widget;

static void rotate_canvas(lv_obj_t *canvas) {
    uint8_t *buf = lv_canvas_get_draw_buf(canvas)->data;
    static uint8_t buf_copy[CANVAS_BUF_SIZE];
    memcpy(buf_copy, buf, sizeof(buf_copy));

    const uint32_t stride = lv_draw_buf_width_to_stride(CANVAS_SIZE, CANVAS_COLOR_FORMAT);
    lv_draw_sw_rotate(buf_copy, buf, CANVAS_SIZE, CANVAS_SIZE, stride, stride,
                      LV_DISPLAY_ROTATION_270, CANVAS_COLOR_FORMAT);
}

static void canvas_draw_rect(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w,
                             lv_coord_t h, lv_color_t color) {
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color;

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_area_t coords = {x, y, x + w - 1, y + h - 1};
    lv_draw_rect(&layer, &dsc, &coords);
    lv_canvas_finish_layer(canvas, &layer);
}

static void canvas_draw_text(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t max_w,
                             const lv_font_t *font, lv_text_align_t align, const char *txt) {
    lv_draw_label_dsc_t dsc;
    lv_draw_label_dsc_init(&dsc);
    dsc.color = LVGL_FOREGROUND;
    dsc.font = font;
    dsc.align = align;
    dsc.text = txt;

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_area_t coords = {x, y, x + max_w, y + CANVAS_SIZE};
    lv_draw_label(&layer, &dsc, &coords);
    lv_canvas_finish_layer(canvas, &layer);
}

static void draw_top(struct minimal_widget *w) {
    if (w->obj == NULL) {
        return;
    }
    lv_obj_t *canvas = lv_obj_get_child(w->obj, 0);
    const struct minimal_state *st = &w->state;

    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    /* Battery bar */
    canvas_draw_rect(canvas, 0, 2, 29, 12, LVGL_FOREGROUND);
    canvas_draw_rect(canvas, 1, 3, 27, 10, LVGL_BACKGROUND);
    uint8_t fill_w = (st->battery > 100) ? 25 : (uint8_t)((st->battery + 2) / 4);
    if (fill_w > 0) {
        canvas_draw_rect(canvas, 2, 4, fill_w, 8, LVGL_FOREGROUND);
    }
    canvas_draw_rect(canvas, 30, 5, 3, 6, LVGL_FOREGROUND);
    canvas_draw_rect(canvas, 31, 6, 1, 4, LVGL_BACKGROUND);

    if (st->charging) {
        canvas_draw_text(canvas, 35, 1, 14, &lv_font_montserrat_12, LV_TEXT_ALIGN_LEFT,
                         LV_SYMBOL_CHARGE);
    }

    /* Split link status icon */
    canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT,
                     st->connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    rotate_canvas(canvas);
}

static void battery_update_cb(struct battery_evt_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    status_widget.state.charging = state.usb_present;
#endif
    status_widget.state.battery = state.level;
    draw_top(&status_widget);
}

static struct battery_evt_state battery_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
    return (struct battery_evt_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(eyelash_min_battery, struct battery_evt_state, battery_update_cb,
                            battery_get_state)
ZMK_SUBSCRIPTION(eyelash_min_battery, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(eyelash_min_battery, zmk_usb_conn_state_changed);
#endif

static void split_update_cb(struct split_evt_state state) {
    status_widget.state.connected = state.connected;
    draw_top(&status_widget);
}

static struct split_evt_state split_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    return (struct split_evt_state){
        .connected = zmk_split_bt_peripheral_is_connected(),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(eyelash_min_split, struct split_evt_state, split_update_cb,
                            split_get_state)
ZMK_SUBSCRIPTION(eyelash_min_split, zmk_split_peripheral_status_changed);

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    status_widget.obj = lv_obj_create(screen);
    lv_obj_set_size(status_widget.obj, 160, 68);
    lv_obj_set_style_bg_color(status_widget.obj, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(status_widget.obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(status_widget.obj, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(status_widget.obj, 0, LV_PART_MAIN);
    lv_obj_align(status_widget.obj, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *top = lv_canvas_create(status_widget.obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(top, status_widget.cbuf, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);

    draw_top(&status_widget);

    eyelash_min_battery_init();
    eyelash_min_split_init();

    return screen;
}
