#include "clip_trainer.h"
#include "kz.h"
#include "gfx.h"
#include "input.h"
#include "menu.h"
#include "z2.h"

/*
* imbued's setup ends with deku link standing at this exact spot and facing,
* with the camera at FFA1. the finish is: hold z, hold up (link walks at
* speeds 2, 4, 6, 6, 6...) and press a: the game takes a on the 61st walking
* frame (walk 59 in imbued's terms) and the spin's first frame, at speed 8,
* comes two frames later. a frame earlier or later and there is no clip.
*/
#define CT_SCENE        0x17                    /* treasure chest shop */
#define CT_FORM_DEKU    3
#define CT_X            (-235.5843963623047f)
#define CT_Z            (254.25750732421875f)
#define CT_FACING       0xFF92                  /* untargeted; z turns link to the camera, FFA1 */
#define CT_WALK_ANGLE   0xFFA1
#define CT_A_FRAME      61
#define CT_SPIN_SPEED   7.9f
#define CT_CLIPPED_Z    860.f                   /* behind the counter */
#define CT_RESULT_WAIT  40                      /* frames to see if the clip happened */
#define CT_NEAR         30.f                    /* how close to the spot the setup is checked */
#define CT_POS_OK       0.001f                  /* the clip takes ~0.01; a state can differ by less than 0.0001 */

enum ct_state {
    CT_IDLE,
    CT_WALK,
    CT_SPUN,
};

static struct {
    enum ct_state   state;
    int32_t         game_frame;
    _Bool           have_prev;
    float           prev_x;
    float           prev_z;
    float           prev_speed;
    uint16_t        prev_facing;
    /* the attempt */
    float           start_x;
    float           start_z;
    uint16_t        start_facing;
    uint16_t        walk_angle;
    _Bool           z_held;
    int             walk_frames;
    int             since_spin;
    _Bool           clipped;
    _Bool           spun;
    _Bool           have_result;
    int             a_frame;                    /* walking frame a was pressed on, 0 = not yet */
} ct;

static _Bool ct_active(void) {
    return kz.clip_trainer && z2_game.scene_index == CT_SCENE && z2_file.current_form == CT_FORM_DEKU;
}

static _Bool ct_near(float x, float z) {
    float dx = x - CT_X;
    float dz = z - CT_Z;
    return dx > -CT_NEAR && dx < CT_NEAR && dz > -CT_NEAR && dz < CT_NEAR;
}

static _Bool ct_pos_ok(float x, float z) {
    float dx = x - CT_X;
    float dz = z - CT_Z;
    return dx > -CT_POS_OK && dx < CT_POS_OK && dz > -CT_POS_OK && dz < CT_POS_OK;
}

static _Bool ct_z_held(void) {
    return (z2_game.common.input[0].raw.pad & BUTTON_Z) != 0;
}

/* the facing the setup should have: z-targeting turns link to the camera */
static uint16_t ct_want_facing(_Bool z_held) {
    return z_held ? CT_WALK_ANGLE : CT_FACING;
}

static _Bool ct_setup_exact(void) {
    return ct_pos_ok(ct.start_x, ct.start_z) && ct.start_facing == ct_want_facing(ct.z_held)
           && ct.walk_angle == CT_WALK_ANGLE && ct.z_held;
}

void clip_trainer_update(void) {
    if(!ct_active()) {
        ct.have_prev = 0;
        ct.state = CT_IDLE;
        return;
    }

    /* only count frames the game ran (kz pause / frame advance) */
    int32_t frame = z2_game.common.gamestate_frames;
    if(ct.have_prev && frame == ct.game_frame) {
        return;
    }
    ct.game_frame = frame;

    z2_actor_t *link = &z2_link.common;
    float x = link->pos_2.x;
    float z = link->pos_2.z;
    float speed = link->xz_speed;
    uint16_t facing = link->rot_2.y;

    /*
    * standing still at the setup spot (e.g. a state was just loaded): ready for a new attempt,
    * whatever the last one was doing
    */
    if(ct.have_prev && ct.state != CT_IDLE && speed == 0.f && ct.prev_speed == 0.f && ct_near(x, z)) {
        ct.state = CT_IDLE;
    }

    if(ct.have_prev) {
        switch(ct.state) {
            case CT_IDLE:
                /* started moving from rest at the setup spot: the final walk */
                if(ct.prev_speed == 0.f && speed > 0.f && speed < CT_SPIN_SPEED && ct_near(ct.prev_x, ct.prev_z)) {
                    ct.state = CT_WALK;
                    ct.start_x = ct.prev_x;
                    ct.start_z = ct.prev_z;
                    ct.start_facing = ct.prev_facing;
                    ct.walk_angle = link->rot_dir.y;
                    ct.z_held = ct_z_held();
                    ct.walk_frames = 1;
                    ct.a_frame = 0;
                    ct.have_result = 0;
                }
                break;
            case CT_WALK:
                if(ct.a_frame == 0 && (z2_game.common.input[0].pad_pressed & BUTTON_A)) {
                    ct.a_frame = ct.walk_frames;
                }
                if(speed >= CT_SPIN_SPEED) {
                    /* the spin's first frame */
                    ct.state = CT_SPUN;
                    ct.since_spin = 0;
                    ct.clipped = 0;
                    ct.spun = 1;
                    ct.have_result = 1;
                } else if(speed > 0.f) {
                    ct.walk_frames++;
                } else {
                    /*
                    * stopped without spinning: a came too late and link ran into the counter, or the
                    * walk was let go of early (nothing to say then).
                    */
                    ct.state = CT_IDLE;
                    if(ct.a_frame != 0 || ct.walk_frames >= CT_A_FRAME) {
                        ct.spun = 0;
                        ct.clipped = 0;
                        ct.have_result = 1;
                    }
                }
                break;
            case CT_SPUN:
                if(z > CT_CLIPPED_Z) {
                    ct.clipped = 1;
                }
                if(++ct.since_spin >= CT_RESULT_WAIT && speed == 0.f) {
                    ct.state = CT_IDLE;
                }
                break;
        }
    }

    ct.prev_x = x;
    ct.prev_z = z;
    ct.prev_speed = speed;
    ct.prev_facing = facing;
    ct.have_prev = 1;
}

static void ct_print_setup(int y, float x, float z, uint16_t facing, _Bool z_held) {
    _Bool pos_ok = ct_pos_ok(x, z);
    uint16_t want = ct_want_facing(z_held);
    gfx_printf_color(16, y, pos_ok ? COLOR_GREEN : COLOR_RED, "pos x %+.5f z %+.5f", x - CT_X, z - CT_Z);
    gfx_printf_color(16, y + 10, facing == want ? COLOR_GREEN : COLOR_RED, "facing %04X (want %04X%s)",
                     facing, want, z_held ? " with z" : "");
}

static int ct_print_result(int y) {
    if(ct.a_frame == 0) {
        gfx_printf_color(16, y, COLOR_RED, "no spin: a wasn't pressed");
        y += 10;
    } else {
        int diff = ct.a_frame - CT_A_FRAME;
        if(diff == 0) {
            gfx_printf_color(16, y, COLOR_GREEN, "spin on the right frame (a on %d)", ct.a_frame);
        } else {
            gfx_printf_color(16, y, COLOR_RED, "spin %d frame%s %s (a on %d/%d)", diff < 0 ? -diff : diff,
                             diff == 1 || diff == -1 ? "" : "s", diff < 0 ? "early" : "late",
                             ct.a_frame, CT_A_FRAME);
        }
        y += 10;
    }
    if(ct.clipped) {
        gfx_printf_color(16, y, COLOR_GREEN, "clipped!");
        y += 10;
    } else if(ct.state == CT_IDLE) {
        gfx_printf_color(16, y, COLOR_RED, ct.spun ? "no clip" : "no clip, ran into the counter");
        y += 10;
        if(!ct_setup_exact()) {
            gfx_printf_color(16, y, COLOR_RED, "the setup was off");
            y += 10;
        }
    }
    return y;
}

void clip_trainer_draw(void) {
    if(!ct_active() || !ct.have_prev) {
        return;
    }
    int y = 50;
    gfx_printf(16, y, "chest clip trainer");
    y += 10;

    if(ct.state == CT_IDLE) {
        /* standing near the spot: how far the setup is from imbued's end point */
        if(ct.prev_speed == 0.f && ct_near(ct.prev_x, ct.prev_z)) {
            ct_print_setup(y, ct.prev_x, ct.prev_z, ct.prev_facing, ct_z_held());
            y += 20;
        }
        if(ct.have_result) {
            gfx_printf(16, y, "last attempt:");
            ct_print_result(y + 10);
        }
        return;
    }

    /* the attempt's setup, as it was when the walk started */
    ct_print_setup(y, ct.start_x, ct.start_z, ct.start_facing, ct.z_held);
    y += 20;
    gfx_printf_color(16, y, ct.walk_angle == CT_WALK_ANGLE ? COLOR_GREEN : COLOR_RED,
                     "walk angle %04X (want %04X)", ct.walk_angle, CT_WALK_ANGLE);
    y += 10;
    if(!ct.z_held) {
        gfx_printf_color(16, y, COLOR_RED, "z wasn't held");
        y += 10;
    }
    if(ct.state == CT_WALK) {
        gfx_printf(16, y, "walking frame %d (a on %d)", ct.walk_frames, CT_A_FRAME);
    } else {
        ct_print_result(y);
    }
}
