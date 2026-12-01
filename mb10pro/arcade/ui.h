#ifndef MB10P_ARCADE_UI_H
#define MB10P_ARCADE_UI_H
#include <stdbool.h>
#include "platform/miwear_system.h"

#define ARCADE_BG 0xff101522u
#define ARCADE_BLUE 0xff235777u
#define ARCADE_MINT 0xff4dba9bu
#define ARCADE_GOLD 0xffd38b41u
#define ARCADE_MUTED 0xff26334bu
#define ARCADE_EVENT_CLICKED 7u
#define ARCADE_HIDDEN (1u << 0)
#define ARCADE_CLICKABLE (1u << 1)
#define ARCADE_SCROLLABLE (1u << 4)

static inline lv_obj_t *arc_box(lv_obj_t *p, int x, int y, int w, int h, uint32_t color)
{
    lv_obj_t *o = lv_obj_create(p, 0);
    if (!o) return 0;
    lv_obj_set_size(o, w, h);
    lv_obj_align(o, LV_ALIGN_TOP_LEFT, x, y);
    lv_obj_clear_flag(o, ARCADE_SCROLLABLE | ARCADE_CLICKABLE);
    lv_obj_set_style_pad_left(o, 0, 0);
    lv_obj_set_style_pad_right(o, 0, 0);
    lv_obj_set_style_pad_top(o, 0, 0);
    lv_obj_set_style_pad_bottom(o, 0, 0);
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, 255, 0);
    return o;
}

static inline lv_obj_t *arc_label(lv_obj_t *p, int y, const char *text)
{
    lv_obj_t *o = lv_label_create(p);
    if (!o) return 0;
    lv_obj_set_width(o, 310);
    lv_obj_align(o, LV_ALIGN_TOP_MID, 0, y);
    lvx_obj_set_style_text(o, (lv_style_t *)LB_TEXT_STYLE_1, 255, 0);
    lv_obj_set_style_text_align(o, 2, 0);
    lv_label_set_text(o, text);
    return o;
}

static inline lv_obj_t *arc_button(lv_obj_t *p, int x, int y, int w, int h,
                                   const char *text, lv_event_cb_t cb, int key)
{
    lv_obj_t *o = lvx_btn_create(p);
    if (!o) return 0;
    lv_obj_set_size(o, w, h);
    lv_obj_align(o, LV_ALIGN_TOP_LEFT, x, y);
    lv_obj_clear_flag(o, ARCADE_SCROLLABLE);
    lvx_btn_set_style_bg_color(o, ARCADE_MUTED);
    lvx_btn_set_text_fmt(o, "%s", text);
    lv_obj_add_event_cb(o, cb, ARCADE_EVENT_CLICKED, (void *)(intptr_t)key);
    return o;
}

static inline void arc_show(lv_obj_t *o, bool show)
{
    if (show) lv_obj_clear_flag(o, ARCADE_HIDDEN);
    else lv_obj_add_flag(o, ARCADE_HIDDEN);
}

static inline int arc_key(lv_event_t *e)
{
    return (int)(intptr_t)lv_event_get_user_data(e);
}

int arcade_chess_create(void *page, lv_obj_t *parent, void *data);
int arcade_blocks_create(void *page, lv_obj_t *parent, void *data);
int arcade_dino_create(void *page, lv_obj_t *parent, void *data);
int arcade_dino_resume(void *page, lv_obj_t *parent, void *data);
int arcade_dino_close(void *page, lv_obj_t *parent, void *data);

#endif
