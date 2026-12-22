#include "trainers.h"
#include "kz.h"
#include "input.h"
#include "laundry_trainer.h"
#include "gfx.h"

static bool laundry_enabled;
static laundry_trainer_t laundry;

static const char *laundry_message(laundry_feedback_t feedback, uint32_t *color) {
    *color = DEFAULT_COLOR;
    switch(feedback) {
    case LP_FIND_START: return "go to final laundry spot";
    case LP_FIX_POSITION: *color = COLOR_RED; return "fix x / y / z first";
    case LP_FIX_ANGLE: *color = COLOR_RED; return "fix facing: 0400";
    case LP_READY: *color = COLOR_GREEN; return "ready: hold up";
    case LP_WALKING: return "up: press a at z 389.66";
    case LP_A_EARLY: *color = COLOR_RED; return "a spin was early";
    case LP_A_LATE: *color = COLOR_RED; return "a spin was late";
    case LP_DR_EARLY: *color = COLOR_RED; return "down-right was early";
    case LP_DR_LATE: *color = COLOR_RED; return "down-right was late";
    case LP_A_PATH_OFF: *color = COLOR_RED; return "x path off at a spin";
    case LP_DR_PATH_OFF: *color = COLOR_RED; return "x path off at down-right";
    case LP_TIMING_OK: *color = COLOR_GREEN; return "timing matched; checking clip";
    case LP_CLIPPED: *color = COLOR_GREEN; return "clip! inputs correct";
    case LP_A_MISSING: *color = COLOR_RED; return "a spin was not pressed";
    case LP_DR_MISSING: *color = COLOR_RED; return "down-right was not held";
    default: *color = COLOR_RED; return "timing matched; wall not cleared";
    }
}

static int laundry_toggle(event_handler_t *handler, menu_event_t event,
                          void **event_data) {
    (void)event_data;
    if(event == MENU_EVENT_ACTIVATE) {
        laundry_enabled = !laundry_enabled;
        laundry_trainer_reset(&laundry);
    } else if(event == MENU_EVENT_UPDATE) {
        menu_checkbox_set((menu_item_t *)handler->subscriber, laundry_enabled);
    }
    return 1;
}

menu_t *create_trainers_menu(void) {
    static menu_t trainers;
    menu_init(&trainers, 0, 0);
    menu_padding_set(&trainers, 0, 2);
    trainers.selected_item = menu_button_add(&trainers, 0, 0, "return", menu_return, NULL);
    menu_item_t *item = menu_checkbox_add(&trainers, 0, 1);
    menu_item_register_event(item, MENU_EVENT_ACTIVATE | MENU_EVENT_UPDATE,
                             laundry_toggle, NULL);
    menu_label_add(&trainers, 2, 1, "laundry pool clip");
    menu_label_add(&trainers, 0, 3, "video finish: up, a, down-right");
    return &trainers;
}

void trainers_update(bool game_advanced) {
    if(!laundry_enabled) return;

    if(game_advanced && !kz.menu_active) {
        z2_input_t *input = &z2_ctxt.input[0];
        laundry_sample_t sample = {
            .x = z2_link.common.pos_2.x,
            .y = z2_link.common.pos_2.y,
            .z = z2_link.common.pos_2.z,
            .angle = z2_link.common.rot_2.y,
            .stick_x = input->raw.x,
            .stick_y = input->raw.y,
            .a = (input->raw.pad & BUTTON_A) != 0,
        };
        laundry_trainer_step(&laundry, sample);
    }

    uint32_t color;
    const char *message = laundry_message(laundry.feedback, &color);
    gfx_printf_color(8, 54, color, "laundry trainer");
    gfx_printf_color(8, 66, color, "%s", message);
    if(laundry.last_valid) {
        uint32_t last_color;
        const char *last = laundry_message(laundry.last_feedback, &last_color);
        gfx_printf_color(8, 78, last_color, "last: %s", last);
    }
    if(laundry.feedback == LP_FIX_POSITION || laundry.feedback == LP_FIX_ANGLE ||
       laundry.feedback == LP_READY) {
        gfx_printf(8, 90, "x -1437.22 z 380.727 a 0400");
    }
}
