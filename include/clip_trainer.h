/*
* clip_trainer.h
*
* trainer for the treasure chest shop counter clip (deku link, imbued's
* setup): checks the setup position and angles, then says whether the spin
* came on the right frame of the final walk, or how many frames early or late.
*/

#ifndef _CLIP_TRAINER_H
#define _CLIP_TRAINER_H

/* called once per kz frame; does nothing outside the chest shop as deku */
void clip_trainer_update(void);

/* draws the trainer's lines, if it is active */
void clip_trainer_draw(void);

#endif
