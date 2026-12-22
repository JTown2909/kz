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

static laundry_feedback_t unresolved_result(laundry_trainer_t *t) {
    if(t->a_bad || t->dr_bad) return t->feedback;
    if(t->phase == WALKING) return LP_A_MISSING;
    if(!t->dr_seen) return LP_DR_MISSING;
    return LP_NO_CLIP;
}

void laundry_trainer_reset(laundry_trainer_t *t) {
    *t = (laundry_trainer_t){0};
    t->feedback = LP_FIND_START;
}

static void rearm(laundry_trainer_t *t) {
    laundry_feedback_t last_feedback = t->last_feedback;
    bool last_valid = t->last_valid;
    laundry_trainer_reset(t);
    t->last_feedback = last_feedback;
    t->last_valid = last_valid;
}

void laundry_trainer_step(laundry_trainer_t *t, laundry_sample_t s) {
    const bool was_finished = t->phase == FINISHED;
    const bool up = s.stick_y >= 65 && s.stick_x >= -12 && s.stick_x <= 12;
    const bool dr = s.stick_x >= 50 && s.stick_y <= -50;
    const bool a_pressed = s.a && !t->a_was_down;
    const bool dr_started = dr && !t->dr_was_down;
    /* The reference video's HUD shows the position before the next input frame. */
    const laundry_sample_t before = t->have_previous ? t->previous : s;

    /* Loading the starting savestate ends an unfinished attempt immediately. */
    if((t->phase == WALKING || t->phase == SPINNING) && at_start(s) &&
       t->have_previous &&
       (difference(t->previous.x, s.x) > 1.0f ||
        difference(t->previous.z, s.z) > 1.0f)) {
        t->last_feedback = unresolved_result(t);
        t->last_valid = true;
        rearm(t);
    }

    if(t->phase == FINISHED && at_start(s) &&
       (t->away_since_result || (up && !t->up_was_down && !s.a && !dr))) {
        rearm(t);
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
        /* The wall approach is not the clip; require Link to emerge beyond it. */
        if(s.x < -1475.0f && s.y < -55.0f && s.z < 430.0f) {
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
                    if(!t->dr_bad) t->feedback = LP_A_PATH_OFF;
                    t->a_bad = true;
                } else if(!t->dr_bad) {
                    t->feedback = LP_TIMING_OK;
                }
            } else if(t->phase == WALKING && !t->dr_bad && s.z > A_Z + 1.0f) {
                t->feedback = LP_A_LATE;
            }

            if(dr_started) {
                t->dr_seen = true;
                if(t->phase != SPINNING || before.z < DR_Z - 1.5f) {
                    t->feedback = LP_DR_EARLY;
                    t->dr_bad = true;
                } else if(before.z > DR_Z + 1.5f) {
                    t->feedback = LP_DR_LATE;
                    t->dr_bad = true;
                } else if(difference(before.x, -1432.62f) > 1.0f) {
                    t->feedback = LP_DR_PATH_OFF;
                    t->dr_bad = true;
                } else if(!t->a_bad) {
                    t->feedback = LP_TIMING_OK;
                }
            }
            if(t->frames > 120) {
                laundry_feedback_t result = unresolved_result(t);
                t->phase = FINISHED;
                t->feedback = result;
            }
        }
    }

    if(t->phase == FINISHED && !at_start(s)) t->away_since_result = true;
    if(t->phase == FINISHED && !was_finished) {
        t->last_feedback = t->feedback;
        t->last_valid = true;
    }
    t->previous = s;
    t->have_previous = true;
    t->a_was_down = s.a;
    t->dr_was_down = dr;
    t->up_was_down = up;
}
