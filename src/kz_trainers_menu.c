#include "trainers.h"
#include "kz.h"
#include "input.h"
#include "laundry_trainer.h"
#include "gfx.h"

static bool laundry_enabled;
static laundry_trainer_t laundry;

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

    const char *message;
    uint32_t color = DEFAULT_COLOR;
    switch(laundry.feedback) {
    case LP_FIND_START: message = "go to final laundry spot"; break;
    case LP_FIX_POSITION: message = "fix x / y / z first"; color = COLOR_RED; break;
    case LP_FIX_ANGLE: message = "fix facing: 0400"; color = COLOR_RED; break;
    case LP_READY: message = "ready: hold up"; color = COLOR_GREEN; break;
    case LP_WALKING: message = "up: press a at z 389.66"; break;
    case LP_A_EARLY: message = "a spin was early"; color = COLOR_RED; break;
    case LP_A_LATE: message = "a spin was late"; color = COLOR_RED; break;
    case LP_DR_EARLY: message = "down-right was early"; color = COLOR_RED; break;
    case LP_DR_LATE: message = "down-right was late"; color = COLOR_RED; break;
    case LP_PATH_OFF: message = "path drifted from reference"; color = COLOR_RED; break;
    case LP_TIMING_OK: message = "timing matched; checking clip"; color = COLOR_GREEN; break;
    case LP_CLIPPED: message = "clip! inputs correct"; color = COLOR_GREEN; break;
    default: message = "inputs matched, no clip"; color = COLOR_RED; break;
    }
    gfx_printf_color(8, 54, color, "laundry trainer");
    gfx_printf_color(8, 66, color, "%s", message);
    if(laundry.feedback == LP_FIX_POSITION || laundry.feedback == LP_FIX_ANGLE ||
       laundry.feedback == LP_READY) {
        gfx_printf(8, 78, "x -1437.22 z 380.727 a 0400");
    }
}
