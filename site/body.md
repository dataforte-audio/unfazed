Four all-pass stages built around 2N5952 JFETs, with the regen resistor
feeding the last stage back into the second — the routing the traced unit
actually uses, not the more obvious one.

The JFET is not a linear variable resistor: its channel current is limited at
the pinch-off value, which reproduces the pedal's ~100 mVpp headroom and the
way its notches fill in at hot levels. The + input node is solved per sample
with two Newton steps from the linear solution.

The LFO is the real Schmitt-trigger RC astable — 150k/470k hysteresis, 15 µF,
3.9M to the reference, a 500kC pot — so its exponential, asymmetric ramp is
part of the sound. It runs 0.14–9.8 Hz, a little wider than the 0.125–10 Hz
Dunlop quotes for the same circuit. Static notches sit at 414 Hz and 2.4 kHz
and sweep to roughly 170–890 Hz and 1.1–4.8 kHz.

REGEN selects Script (open), Block (22k) or More (18k); DEPTH scales the LFO
swing, which the stock pedal has no control for.

## Deviations

The bias is fixed at the properly set-up value rather than being adjustable,
the internal 200k MIX trim is fixed, and the level is matched to bypass instead
of tracking the original's gain. See the README.
