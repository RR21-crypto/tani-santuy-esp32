/*
 * Games: a menu of small games. Picking one builds it in the same screen; its back button
 * or edge-swipe returns to the menu, and back from the menu returns to Home.
 */
#include <stdint.h>
#include "app_registry.h"
#include "app_sm.h"
#include "ui/ui_common.h"
#include "farm/farm_art.h"
#include "farm/farm_game.h"
#include "game.h"

static const game_desc_t *const games[] = {
    &farm_game,
};
#define GAME_COUNT  (sizeof(games) / sizeof(games[0]))

static lv_obj_t *root;
static const game_desc_t *active;

static void menu_show(void);

static void game_close(void)
{
    if (active) {
        if (active->destroy) {
            active->destroy();
        }
        active = NULL;
    }
    if (root) {
        lv_obj_clean(root);
    }
}

// Deferred: exit_cb is usually called from an event of an object that is about to be deleted
static void exit_async(void *arg)
{
    (void)arg;
    if (!root) {
        return;
    }
    game_close();
    menu_show();
}

static void game_exit(void)
{
    lv_async_call(exit_async, NULL);
}

static void open_async(void *arg)
{
    if (!root) {
        return;
    }
    lv_obj_clean(root);
    active = games[(uintptr_t)arg];
    active->create(root, game_exit);
}

static void card_clicked(lv_event_t *e)
{
    lv_async_call(open_async, lv_event_get_user_data(e));
}

static void back_clicked(lv_event_t *e)
{
    (void)e;
    app_sm_request_close();
}

static void menu_show(void)
{
    const ui_palette_t *p = ui_palette();
    lv_obj_set_style_text_color(root, lv_color_hex(p->text), 0);

    lv_obj_t *head = lv_obj_create(root);
    lv_obj_remove_style_all(head);
    lv_obj_set_size(head, UI_SCREEN_W, UI_TITLEBAR_H);

    lv_obj_t *back = lv_button_create(head);
    lv_obj_set_size(back, 56, 40);
    lv_obj_align(back, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_set_style_bg_opa(back, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(back, 0, 0);
    lv_obj_set_style_text_color(back, lv_color_hex(p->text), 0);
    lv_obj_add_event_cb(back, back_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *arrow = lv_label_create(back);
    lv_label_set_text(arrow, LV_SYMBOL_LEFT);
    lv_obj_center(arrow);

    lv_obj_t *title = lv_label_create(head);
    lv_label_set_text(title, "Games");
    lv_obj_set_style_text_font(title, &ui_font_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(p->text), 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *list = lv_obj_create(root);
    lv_obj_remove_style_all(list);
    lv_obj_set_size(list, UI_SCREEN_W, UI_SCREEN_H - UI_STATUSBAR_H - UI_TITLEBAR_H);
    lv_obj_set_pos(list, 0, UI_TITLEBAR_H);
    lv_obj_set_style_pad_all(list, 16, 0);
    lv_obj_set_style_pad_row(list, 12, 0);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);

    for (uintptr_t i = 0; i < GAME_COUNT; i++) {
        const game_desc_t *g = games[i];
        lv_obj_t *card = lv_button_create(list);
        lv_obj_set_size(card, lv_pct(100), 104);
        lv_obj_set_style_bg_color(card, lv_color_hex(p->glass_bg), 0);
        lv_obj_set_style_bg_opa(card, ui_night_is_enabled() ? LV_OPA_90 : LV_OPA_80, 0);
        lv_obj_set_style_border_color(card, lv_color_hex(g->color), 0);
        lv_obj_set_style_border_side(card, LV_BORDER_SIDE_LEFT, 0);
        lv_obj_set_style_border_width(card, 6, 0);
        lv_obj_set_style_shadow_width(card, 0, 0);
        lv_obj_set_style_radius(card, 18, 0);
        lv_obj_set_style_pad_all(card, 12, 0);
        lv_obj_add_event_cb(card, card_clicked, LV_EVENT_CLICKED, (void *)i);

        lv_obj_t *img = lv_image_create(card);
        lv_image_set_src(img, g->icon);
        lv_obj_align(img, LV_ALIGN_LEFT_MID, 0, 0);

        lv_obj_t *name = lv_label_create(card);
        lv_label_set_text(name, g->name);
        lv_obj_set_style_text_font(name, &ui_font_24, 0);
        lv_obj_set_style_text_color(name, lv_color_hex(p->text), 0);
        lv_obj_align(name, LV_ALIGN_TOP_LEFT, 88, 6);

        lv_obj_t *desc = lv_label_create(card);
        lv_label_set_text(desc, g->desc);
        lv_obj_set_width(desc, 330);
        lv_label_set_long_mode(desc, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_font(desc, &ui_font_14, 0);
        lv_obj_set_style_text_color(desc, lv_color_hex(p->text_dim), 0);
        lv_obj_align(desc, LV_ALIGN_TOP_LEFT, 88, 40);
    }
}

static void games_create(lv_obj_t *parent)
{
    root = parent;
    active = NULL;
    menu_show();
}

static void games_destroy(void)
{
    lv_async_call_cancel(exit_async, NULL);
    for (uintptr_t i = 0; i < GAME_COUNT; i++) {
        lv_async_call_cancel(open_async, (void *)i);
    }
    if (active && active->destroy) {
        active->destroy();
    }
    active = NULL;
    root = NULL;        // the screen and everything on it is deleted by the state machine
}

static bool games_back(void)
{
    if (!active) {
        return false;
    }
    if (active->on_back && active->on_back()) {
        return true;
    }
    game_close();
    menu_show();
    return true;
}

static void games_tick(void)
{
    if (active && active->on_tick) {
        active->on_tick();
    }
}

static void games_event(hub_event_id_t event, int arg)
{
    if (active && active->on_event) {
        active->on_event(event, arg);
    }
}

static const app_desc_t games_app = {
    .name = "Games",
    .icon = LV_SYMBOL_PLAY,
    .icon_img = &farm_img[FARM_IMG_APP_ICON],
    .color = 0x2E7D32,
    .order = 55,
    .fullscreen = true,
    .create = games_create,
    .destroy = games_destroy,
    .on_back = games_back,
    .on_tick = games_tick,
    .on_event = games_event,
};
HUB_REGISTER_APP(games_app);
