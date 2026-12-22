# Laundry Pool trainer

Open kz's main menu, choose **trainers**, and enable **laundry pool clip**.
The overlay appears during play. It does not change the game's inputs or
position. Return to the recorded starting position to begin another attempt.

This trainer is calibrated to the successful `2026-12-22 04-34-43.mkv`
finish. At rest, Link should be near X `-1437.22`, Y `-16.1233`, Z
`380.727`, facing `0x0400`. The trainer checks this before judging input
timing. It watches the game's per-frame input, including macro playback.

The recording shows A being pressed when the prior game frame ended near
X `-1436.16`, Z `389.664`, and down-right starting when the prior frame
ended near X `-1432.62`, Z `419.454`. The tolerance is narrower than one
movement frame. The trainer reports A early or late, down-right early or
late, missed presses, or where the X path drifted from the reference.
It reports success only after Link clears the wall and reaches the far
side (X < `-1475`, Y < `-55`, Z < `430`). Reaching the wall alone is not
a success. If input timing matches but Link does not clear the wall, it
says so. The previous attempt's result remains visible after loading the
starting state, so quick retries do not erase the explanation.

These checks describe this recorded finish. Other laundry pool setups and
different final stick sequences need their own reference trace.

## Building the test9 JP 1.0 ROM

With the N64 toolchain installed, build this checkout's `runner-requests`
branch (including the trainer changes) with `make kz-lite-NZSJ10`. Then use
the `tools/repatch_test9.py` script with the original test9 patch package
and already patched ROM:

```sh
python3 tools/repatch_test9.py \
    /path/to/kz-lite-test9-jp10.z64 \
    /path/to/kz-savestates-v4-test9 \
    /path/to/kz-lite-laundry-trainer.z64 \
    --from-build .
```

The script checks that the input contains the exact test9 payload, replaces
the source and hook artifacts, and preserves the original game loader backup.
It writes a separate ROM; it never overwrites the supplied one.
