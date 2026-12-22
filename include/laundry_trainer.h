#ifndef KZ_LAUNDRY_TRAINER_H
#define KZ_LAUNDRY_TRAINER_H

#include <stdint.h>
#include <stdbool.h>

/* Position is sampled after a game frame; controls are the input for that frame. */
typedef struct {
    float x, y, z;
    uint16_t angle;
    int8_t stick_x, stick_y;
    bool a;
} laundry_sample_t;

typedef enum {
    LP_FIND_START,
    LP_FIX_POSITION,
    LP_FIX_ANGLE,
    LP_READY,
    LP_WALKING,
    LP_A_EARLY,
    LP_A_LATE,
    LP_DR_EARLY,
    LP_DR_LATE,
    LP_A_PATH_OFF,
    LP_DR_PATH_OFF,
    LP_TIMING_OK,
    LP_CLIPPED,
    LP_NO_CLIP,
    LP_A_MISSING,
    LP_DR_MISSING,
} laundry_feedback_t;

typedef struct {
    laundry_sample_t previous;
    laundry_feedback_t feedback;
    laundry_feedback_t last_feedback;
    uint8_t phase;
    uint8_t frames;
    bool have_previous;
    bool a_was_down;
    bool dr_was_down;
    bool up_was_down;
    bool a_bad;
    bool dr_bad;
    bool dr_seen;
    bool away_since_result;
    bool last_valid;
} laundry_trainer_t;

void laundry_trainer_reset(laundry_trainer_t *trainer);
void laundry_trainer_step(laundry_trainer_t *trainer, laundry_sample_t sample);

#endif
