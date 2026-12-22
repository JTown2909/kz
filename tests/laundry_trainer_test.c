#include <assert.h>
#include <stdio.h>
#include "laundry_trainer.h"

static laundry_sample_t sample(float x, float z, int angle, int sx, int sy, bool a) {
    return (laundry_sample_t){x, -16.1233f, z, angle, sx, sy, a};
}

static void start(laundry_trainer_t *t) {
    laundry_trainer_reset(t);
    laundry_trainer_step(t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, false));
    assert(t->feedback == LP_READY);
    laundry_trainer_step(t, sample(-1437.22f, 380.727f, 0x0400, 0, 80, false));
    assert(t->feedback == LP_WALKING);
}

int main(void) {
    laundry_trainer_t t;
    laundry_trainer_reset(&t);
    laundry_trainer_step(&t, sample(-1437.10f, 380.727f, 0x0400, 0, 0, false));
    assert(t.feedback == LP_FIX_POSITION);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0500, 0, 0, false));
    assert(t.feedback == LP_FIX_ANGLE);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.87f, 383.706f, 0x04de, 0, 80, false));
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    assert(t.feedback == LP_TIMING_OK);
    laundry_trainer_step(&t, sample(-1434.03f, 407.538f, 0x04fd, 0, 80, false));
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 0, 80, false));
    laundry_trainer_step(&t, sample(-1445.0f, 434.245f, 0xa304, 69, -69, false));
    assert(t.feedback == LP_TIMING_OK);
    laundry_sample_t emerged = sample(-1490.51f, 401.400f, 0x9290, 69, -69, false);
    emerged.y = -81.962f;
    laundry_trainer_step(&t, emerged);
    assert(t.feedback == LP_CLIPPED);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.87f, 383.706f, 0x04de, 0, 80, false));
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, true));
    assert(t.feedback == LP_A_EARLY);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1434.03f, 407.538f, 0x04fd, 0, 80, true));
    assert(t.feedback == LP_A_LATE);

    start(&t);
    laundry_trainer_step(&t, sample(-1437.00f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    assert(t.feedback == LP_A_PATH_OFF);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    laundry_trainer_step(&t, sample(-1430.00f, 419.454f, 0x9754, 0, 80, false));
    laundry_trainer_step(&t, sample(-1429.00f, 434.245f, 0xa304, 69, -69, false));
    assert(t.feedback == LP_DR_PATH_OFF);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    laundry_trainer_step(&t, sample(-1434.03f, 407.538f, 0x04fd, 0, 80, false));
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 69, -69, false));
    assert(t.feedback == LP_DR_EARLY);
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 0, 80, true));
    assert(t.feedback == LP_DR_EARLY);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 0, 80, false));
    laundry_trainer_step(&t, sample(-1431.20f, 431.370f, 0x9754, 0, 80, false));
    laundry_trainer_step(&t, sample(-1430.00f, 440.000f, 0x9754, 69, -69, false));
    assert(t.feedback == LP_DR_LATE);

    laundry_trainer_reset(&t);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, false));
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, true));
    assert(t.feedback == LP_A_EARLY);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, false));
    assert(t.feedback == LP_A_EARLY);
    assert(t.last_valid && t.last_feedback == LP_A_EARLY);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 80, false));
    assert(t.feedback == LP_READY);
    assert(t.last_valid && t.last_feedback == LP_A_EARLY);
    laundry_trainer_step(&t, sample(-1436.87f, 383.706f, 0x04de, 0, 80, false));
    assert(t.feedback == LP_WALKING);

    start(&t);
    for(int i = 0; i < 125; i++)
        laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    assert(t.feedback == LP_A_MISSING);
    assert(t.last_valid && t.last_feedback == LP_A_MISSING);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    for(int i = 0; i < 125; i++)
        laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 0, 80, false));
    assert(t.feedback == LP_DR_MISSING);
    assert(t.last_valid && t.last_feedback == LP_DR_MISSING);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 0, 80, false));
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 69, -69, false));
    assert(t.feedback == LP_TIMING_OK);
    for(int i = 0; i < 125; i++)
        laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 69, -69, false));
    assert(t.feedback == LP_NO_CLIP);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, false));
    assert(t.feedback == LP_READY);
    assert(t.last_valid && t.last_feedback == LP_NO_CLIP);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.87f, 383.706f, 0x04de, 0, 80, true));
    assert(t.feedback == LP_A_EARLY);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, false));
    assert(t.feedback == LP_READY);
    assert(t.last_valid && t.last_feedback == LP_A_EARLY);

    start(&t);
    laundry_trainer_step(&t, sample(-1436.16f, 389.664f, 0x04d7, 0, 80, false));
    laundry_trainer_step(&t, sample(-1435.10f, 398.601f, 0x04d7, 0, 80, true));
    laundry_trainer_step(&t, sample(-1432.62f, 419.454f, 0x9754, 0, 80, false));
    laundry_trainer_step(&t, sample(-1445.0f, 434.245f, 0xa304, 69, -69, false));
    assert(t.feedback == LP_TIMING_OK);
    laundry_trainer_step(&t, sample(-1437.22f, 380.727f, 0x0400, 0, 0, false));
    assert(t.feedback == LP_READY);
    assert(t.last_valid && t.last_feedback == LP_NO_CLIP);

    puts("laundry trainer: emerged clip, setup, A/DR early/late/missing/path, no clip, reset passed");
    return 0;
}
