#include "laundry_trainer.h"

/* Reference: successful 2026-12-22 recording, from the final standing spot. */
#define START_X (-1437.22f)
#define START_Y (-16.1233f)
#define START_Z (380.727f)
#define START_ANGLE 0x0400
#define A_Z (389.664f)
#define DR_Z (419.454f)

enum { FINDING, READY, WALKING, SPINNING, FINISHED };

static float difference(float a, float b) { return a > b ? a - b : b - a; }

static bool at_start(laundry_sample_t s) {
    int angle_error = (int16_t)(s.angle - START_ANGLE);
    return difference(s.x, START_X) <= 0.03f &&
           difference(s.y, START_Y) <= 0.5f &&
           difference(s.z, START_Z) <= 0.03f &&
           angle_error >= -0x20 && angle_error <= 0x20;
}

void laundry_trainer_reset(laundry_trainer_t *t) {
    *t = (laundry_trainer_t){0};
    t->feedback = LP_FIND_START;
}

void laundry_trainer_step(laundry_trainer_t *t, laundry_sample_t s) {
    const bool up = s.stick_y >= 65 && s.stick_x >= -12 && s.stick_x <= 12;
    const bool dr = s.stick_x >= 50 && s.stick_y <= -50;
    const bool a_pressed = s.a && !t->a_was_down;
    const bool dr_started = dr && !t->dr_was_down;
    /* The reference video's HUD shows the position before the next input frame. */
    const laundry_sample_t before = t->have_previous ? t->previous : s;

    if(t->phase == FINISHED && t->away_since_result && at_start(s)) {
        laundry_trainer_reset(t);
    }

    if(t->phase == FINDING) {
        if(at_start(s)) {
            t->phase = READY;
            t->feedback = LP_READY;
        } else if(difference(s.x, START_X) <= 10.0f &&
                  difference(s.z, START_Z) <= 10.0f) {
            int angle_error = (int16_t)(s.angle - START_ANGLE);
            t->feedback = difference(s.x, START_X) > 0.03f ||
                          difference(s.y, START_Y) > 0.5f ||
                          difference(s.z, START_Z) > 0.03f ?
                          LP_FIX_POSITION :
                          (angle_error < -0x20 || angle_error > 0x20 ?
                           LP_FIX_ANGLE : LP_READY);
        } else {
            t->feedback = LP_FIND_START;
        }
    } else if(t->phase == READY) {
        if(up) {
            t->phase = WALKING;
            t->feedback = LP_WALKING;
        } else if(dr_started || a_pressed) {
            t->phase = FINISHED;
            t->feedback = dr_started ? LP_DR_EARLY : LP_A_EARLY;
        } else if(!at_start(s)) {
            t->phase = FINDING;
            t->feedback = LP_FIX_POSITION;
        }
    } else if(t->phase == WALKING || t->phase == SPINNING) {
        if(t->frames < 255) t->frames++;
        if(s.x < -1438.0f && s.z > 430.0f) {
            t->phase = FINISHED;
            t->feedback = LP_CLIPPED;
        } else {
            if(a_pressed && t->phase == WALKING) {
                t->phase = SPINNING;
                if(before.z < A_Z - 1.0f) {
                    if(!t->dr_bad) t->feedback = LP_A_EARLY;
                    t->a_bad = true;
                } else if(before.z > A_Z + 1.0f) {
                    if(!t->dr_bad) t->feedback = LP_A_LATE;
                    t->a_bad = true;
                } else if(difference(before.x, -1436.16f) > 0.5f) {
                    if(!t->dr_bad) t->feedback = LP_PATH_OFF;
                    t->a_bad = true;
                } else if(!t->dr_bad) {
                    t->feedback = LP_TIMING_OK;
                }
            } else if(t->phase == WALKING && !t->dr_bad && s.z > A_Z + 1.0f) {
                t->feedback = LP_A_LATE;
            }

            if(dr_started) {
                if(t->phase != SPINNING || before.z < DR_Z - 1.5f) {
                    t->feedback = LP_DR_EARLY;
                    t->dr_bad = true;
                } else if(before.z > DR_Z + 1.5f) {
                    t->feedback = LP_DR_LATE;
                    t->dr_bad = true;
                } else if(difference(before.x, -1432.62f) > 1.0f) {
                    t->feedback = LP_PATH_OFF;
                    t->dr_bad = true;
                } else if(!t->a_bad) {
                    t->feedback = LP_TIMING_OK;
                }
            }
            if(t->frames > 45 || s.z > 455.0f) {
                bool no_a = t->phase == WALKING;
                t->phase = FINISHED;
                if(no_a && !t->dr_bad) t->feedback = LP_A_LATE;
                else if(!t->a_bad && !t->dr_bad && t->feedback == LP_TIMING_OK)
                    t->feedback = LP_NO_CLIP;
            }
        }
    }

    if(t->phase == FINISHED && !at_start(s)) t->away_since_result = true;
    t->previous = s;
    t->have_previous = true;
    t->a_was_down = s.a;
    t->dr_was_down = dr;
}
