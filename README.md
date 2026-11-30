# Unfazed — four-stage JFET phaser

![Unfazed](screenshot.png)

An LV2 / VST3 / CLAP / JACK emulation of the **MXR Phase 90** in its
**EVH90** signature form: the four-stage JFET phaser with the block-logo
regen resistor on a switch, plus the depth and regen controls of the
modern "Zenith"-style builds. Written in [Faust](https://faust.grame.fr),
built with [DPF](https://github.com/DISTRHO/DPF), with a scalable cairo
pedal face and a matching modgui.

The original is a one-knob pedal; our faceplate carries SPEED, DEPTH and
a three-position REGEN switch (SCRIPT / BLOCK / MORE). The DSP is the
traced circuit, not a generic phaser: the bias point, the JFET operating
range, the LFO's exponential ramp and its asymmetric duty cycle, and the
dry/wet mixer all come from the schematic and published measurements.

## Signal path

```
in ──R1 10k─C1 10n─┬── buffer ──┬────────────── dry ──────────────┐
                   R2 470k      │                                  │
                   (33 Hz HP)   ├─ stage 1 ─ stage 2 ─ stage 3 ─ stage 4 ─ wet ─┤
                                │             ▲                                  │
                                │             └── regen R16 22k (or 18k / open) ──┤
                                │                                                │
                                └────────────────────────────────────────────────┤
                                                                                 ▼
                                                     PNP mixer (150k/150k, 56k) ── C6 47n ─ out
```

**Input buffer.** R1 10k, C1 10n and R2 470k to the 5.1 V reference: a
33 Hz highpass and a 0.979 divider into the TL072 follower (ElectroSmash,
Aion FX).

**Four identical all-pass stages.** An inverting op-amp stage (R3/R4 =
10k/10k) with the phase network at its + input: C2 47n into R5 22k in
parallel with a 2N5952 JFET. Each stage is `H(s) = (sτ−1)/(sτ+1)` with
`τ = 47n · (22k ∥ rds)`, so it inverts at DC and passes at HF. Four
stages give 720° of phase shift and therefore two notches at
`0.414·f0` and `2.414·f0`, `f0 = 1/(2π·47n·(22k∥rds))` (ElectroSmash,
Rob Strand, Aion FX).

**JFET as a voltage-controlled resistor.** 2N5952 matched quad,
`Vgs(off) = −2.3 V`, `Idss = 6 mA` (Aion measured −2.21…−2.35 V on a
block-logo quad, PedalPCB 4.7–4.8 mA / −1.75 V). The channel current is
limited at the pinch-off value, `Id = Isat·tanh(2·Vds/(Vgs−Vp))`,
`Isat = β(Vgs−Vp)²`: the slope at zero is the textbook
`2β(Vgs−Vp)` and `(Vgs−Vp)/2` is where the current peaks — which is why
the pedal's headroom is only about 100 mVpp (viva-analog). Solving the
+ input node per sample with this current makes the pedal compress and
fill its notches in at hot levels, as the hardware does.

**Regen.** From the last stage output back into the *second* stage's
summing node (R7/R16) — the block-logo routing traced by Aion FX and
described by ElectroSmash ("default in MXR Phase 90 is the 2nd stage").
R16 22k = block logo; 18k is Aion's hotter "position II"; open is the
script logo. The feedback carries a one-sample delay, which is physical
(the loop closes through the op-amps) and lets Faust schedule it.

**Output mixer.** A PNP common-emitter stage: dry and wet each through
150k into the base, 150k from collector to base (the gain trim, which is
how Tonepad's level mod works), 56k collector load. That is an inverting
summer of −R19/150k per input. C6 47n with the output network is a 22 Hz
highpass. The original's internal 200k MIX/level trim is fixed so the
default (script) setting is level with bypass.

**LFO.** The Phase 90's Schmitt-trigger + RC astable: an op-amp with
150k/470k hysteresis, a 15 µF timing capacitor charged through the 500kC
SPEED pot (with the 3.3–5k series resistor builders fit to tame the
fully-clockwise end; we use 6.8k, which puts the top rate at Dunlop's
10 Hz), and 3.9M to the reference. The capacitor waveform is an
exponential ramp between the two thresholds, which is asymmetric (the
reference is 5.1 V, not mid-rail) — the "weird pseudo triangle" players
describe. The gate control voltage is that ramp attenuated to 0.30 Vpp by
the 1M/3.9M divider and mixed with the 250k BIAS trim (viva-analog
measured 0.30 Vpp at the gates). The trim is fixed at the factory point
where a properly set-up Phase 90 sweeps without driving the JFET to
either extreme (Rob Strand).

## Controls

| Control | Range | What it does |
|---|---|---|
| **SPEED** | 0–10 (pot position) | LFO rate: 0.14 Hz at minimum, 9.8 Hz at maximum, ≈1 Hz at noon. Quarter-hour positions: 9:00 = 0.25 Hz, 10:00 = 0.37 Hz, 12:00 = 0.96 Hz, 2:00 = 3.3 Hz. |
| **DEPTH** | 0–10 | Scales the LFO swing at the JFET gates around the fixed bias point. 10 = the stock pedal's full 0.30 Vpp; 0 = a static comb at 414 Hz / 2.4 kHz. |
| **REGEN** | SCRIPT / BLOCK / MORE | Feedback resistor: open = script logo (deepest notches, no mid hump), 22k = block logo (the EVH90's default "modern" mode), 18k = Aion's hotter position II. |
| **footswitch** | — | Bypass, 10 ms crossfade; the blue LED follows it. |

With the factory bias and full depth the notches sweep from about
**170 Hz to 890 Hz** (first notch) and **1.1 kHz to 4.8 kHz** (second
notch), from `rds(Vgs)` over the 0.30 Vpp window. That matches the two
published data points: the best bias setting bottoms out around 160 Hz
(Annabelle Khoo's simulation) and the upper notch reaches ~5 kHz
(DAFx-14's white-noise spectrograms of a real unit).

## Presets

Presets are data: `presets/unfazed.json` → `make presets` → the checked-in
`plugins/Unfazed/Presets.hpp` (DPF programs, exported to LV2
`presets.ttl`/`manifest.ttl` and to the VST3/CLAP program lists).

| Preset | Settings | Source |
|---|---|---|
| Classic EVH | SPEED 9:00, DEPTH 10, SCRIPT | MXR EVH90 instructions, *Sample Settings*: "Speed knob to 9:00, Script switch in" |
| EVH live | SPEED 10:00, DEPTH 10, SCRIPT | Guitar World, Feb 2016 rig settings: "EVH Phase 90: Speed — 10 o'clock; Script switch — On"; Eddie in Guitar World: "between 9 and 10 o'clock" |
| Pseudo Leslie | SPEED 12:00, DEPTH 10, SCRIPT | MXR EVH90 instructions, *Sample Settings*: "Speed knob to 12:00, Script switch in" |
| Block logo | SPEED 12:00, DEPTH 10, BLOCK | Dunlop's description of the block-logo mode (feedback in circuit, "light harmonic distortion … more accentuated swoosh") |
| Trower swirl | SPEED 2:00, DEPTH 10, BLOCK | Eddie's Guitar World interview (the friend whose Phase 90 he first heard played Robin Trower covers at "about two o'clock") + Guitar World's tip that the block logo suits that sound |
| Hot regen | SPEED 12:00, DEPTH 10, MORE | Aion FX Zenith: regen position II (18k) is "slightly more intense than the block mode" |
| Slow shimmer | SPEED 7:00, DEPTH 10, BLOCK | house setting |
| Half depth | SPEED 9:30, DEPTH 6, SCRIPT | house setting for the DEPTH control (the stock pedal has none) |

No knobs are invented for Eddie: he said he "locked into that one setting"
between 9 and 10 o'clock, and the EVH90 manual's two sample settings
confirm the range. No other artist's Phase 90 settings are published.

## GUI

The pedal face is drawn with cairo in a fixed 320×540 design space
(`plugins/Unfazed/Artwork.hpp`) and shared by the plugin UI and the modgui
renderer, so both look the same. It is resizable (aspect kept, from 0.5×)
and HiDPI-aware; knobs drag (Shift = fine), wheel, double-click to reset,
the REGEN switch cycles, the tread toggles bypass.

The paint job is **our own** diagonal-stripe scheme (cream body, orange
and black bands) — a nod to the signature pedal's look without copying the
Frankenstein artwork, which is trade dress. The wordmarks ("UNFAZED" in
Anton, "dataforte" in Bitcount Grid Double) are baked into path tables by
`tools/gen_brand.py`, so the UI and the modgui render identically on
machines without those fonts (both are SIL OFL; see
`plugins/Unfazed/fonts/`).

Linux UIs are `ui:X11UI`; on Wayland they run through XWayland (LV2 has no
Wayland UI type).

## Building and testing

```sh
git clone --recurse-submodules <repo>
make                      # LV2 (+UI, +modgui), VST3, CLAP, JACK standalone in bin/
make NOUI=true            # DSP only (build hosts without cairo/X11)
make test-all             # DSP behaviour, CLAP, real UI under Xvfb, modgui in Chrome
make install-all INSTALL_DIR=~/.lv2 VST3_DIR=~/.vst3 CLAP_DIR=~/.clap BIN_DIR=~/.local/bin
```

`make dsp` regenerates `src/unfazed.cc` from `src/unfazed.dsp` with the
guitarix `dsp2cc`; `make brand` regenerates the wordmark headers (needs
fontTools); `make presets` regenerates the program table; `make modgui`
and `make screenshot` render from the artwork.

`make test` loads the LV2 with the raw C API (`tests/lv2host.h`, which
provides the urid:map and options features DPF requires) and checks the
circuit's measured behaviour: both notches at 414 Hz / 2.4 kHz for the
factory bias, the same positions at 44.1/48/96/192 kHz, the regen's mid
hump and notch filling, the DEPTH sweep, the LFO rates (0.25 / 0.96 /
9.1 Hz at SPEED 2 / 5 / 9), the 33 Hz highpass, unity level, exact and
click-free bypass, and a random-control stress. `make test-ui` drives the
real UI under Xvfb (drags, wheel, double-click, switch cycling, bypass,
resizing) and `make test-modgui` compares a headless-Chrome render of the
modgui with the cairo artwork, per control.

CPU: **0.78 % of one x86-64 core** at 48 kHz (60 s of audio in 256-sample
blocks, `bin/unfazed.lv2/unfazed_dsp.so`). A Pi 4 core is roughly 5–6×
slower on this kind of code, so expect about 4–5 %.

## Deviations and estimates

Every constant above is from the schematic, a measurement or a cited
source. Where the model cannot know, it says so:

- **Pot taper.** The reverse-audio 500kC SPEED pot is approximated by
  `500k·(1−x)³` (the house approximation; see the other Dataforte
  pedals). The absolute rate law is anchored at both ends to Dunlop's
  published 0.125–10 Hz for the same LFO (the Phase 95).
- **Series resistor.** The 6.8k in series with the pot is the
  "3.3k/5k to remove the dead spot at fully CW" fix recommended in
  Tonepad's build reports, scaled so the maximum rate is 10 Hz.
- **Bias trim.** The pedal has an internal 250k trim; we fix it at
  Vgs = −2.19 V (the centre of the 0.30 Vpp window), which reproduces
  the published sweep (lowest notch ~160–190 Hz, upper notch to ~5 kHz)
  and keeps the JFET off both extremes. A different trim shifts the
  whole sweep, as it does on the hardware.
- **JFET parameters.** Vgs(off) = −2.3 V and Idss = 6 mA are typical
  values inside the measured ranges of the matched quads quoted above.
  All four JFETs are identical (the pedal uses a matched quad).
- **Op-amps** are ideal. The stage corners never exceed ~2.2 kHz and the
  TL062's 3 MHz gain-bandwidth is far above that, so this is well inside
  the model's accuracy.
- **DEPTH is ours** (the stock pedal has none). It scales the LFO swing
  around the fixed bias point; the Aion Zenith's depth pot instead alters
  the bias divider, which also moves the sweep centre.
- **The third regen position is ours** (the EVH90 has a two-position
  Script button; the 18k position comes from Aion's Zenith).
- **Level trim.** The original's internal 200k MIX pot is fixed so the
  default (script) setting is level with bypass: measured −0.1 dB on
  white noise, with BLOCK at +2.0 dB and MORE at +2.7 dB (the regen path
  genuinely adds gain).
- **Not modelled:** JFET mismatch, op-amp noise and the pedal's
  non-true-bypass input loading (bypass here is an exact, click-free
  crossfade), and the mixer transistor's own compression beyond the
  inverting-summer model.
- **Bilinear warping** above ~8 kHz at 48 kHz is the usual TPT warping;
  it is inaudible for this circuit.

## Sources

- **Aion FX, *Zenith Vintage Phaser* kit documentation** (2025): the
  full schematic with modern part values (R1–R28, C1–C12, the 500kC
  SPEED and 500kB depth pots, the TL072/TL062/TL022 line-up, the
  2SK208-GR/2N3906 substitutions), the regen switch positions, the bias
  procedure, and the resistor variations (22k vs 24k, 22k vs 24k/27k
  regen).
- **ElectroSmash, *MXR Phase 90 Analysis***: the block diagram, the
  elementary all-pass cell and its `f = tan(φ/2)/(2πRC)` notch formula,
  the script/block/EVH history ("the EVH model has an additional
  potentiometer to adjust [the feedback] intensity", "the script button
  toggles … switching the R28 feedback resistor"), the output mixer, the
  LFO topology and its bias.
- **R.G. Keen, *Phase 90 — original schematic*** (geofex, `p90ramp.pdf`):
  the 200k MIX/level trim at the output and the original topology.
- **viva-analog, *MXR Phase 90: CV analysis & depth control***: the
  measured 1.40 Vpp triangle at the timing cap and 0.30 Vpp at the
  gates, the 1M/3.9M CV divider, the ~100 mVpp JFET headroom, and the
  role of the 250k bias trim.
- **Rob Strand** (diystompboxes.com): the notch constants
  (0.414/2.414), and that "in a properly set-up Phase 90 the LFO range
  does not cycle the JFET to extremes" — the bias point we fix.
- **Annabelle Khoo, *MXR Phase 90 simulation***: the bias sweet spot
  (75–80 % of the trim, lowest notch 160 Hz at 78.9 %).
- **DAFx-14, *Physical Modeling of the MXR Phase 90*** (Eichas et al.):
  the state-space model and the white-noise spectrograms showing the
  notches sweeping up to ~5 kHz.
- **Tonepad Phase 90** project page and build reports: the 500k
  reverse-audio speed pot with a 3.3–5k series resistor, the 150k
  collector-base resistor as the level trim (Rob Strand's note).
- **PedalPCB forum, *This Week on the Breadboard: Phase 90***: a
  breadboard trace with 2N5952 Idss 4.7–4.8 mA / Vp ≈ 1.75 V and the
  JFET-matching discussion.
- **MXR/Dunlop EVH90 Phase Shifter instructions** (92503003509): the
  Script switch, the blue LED, the two *Sample Settings* ("Classic EVH",
  "Pseudo Leslie"), and the "Script logo mode" default.
- **Guitar World**: *Eddie Van Halen on how he used his MXR Phase 90 &
  Flanger pedals* ("I used it with the control set between 9 and 10
  o'clock … I just locked into that one setting") and the February 2016
  live-rig settings (Speed 10 o'clock, Script on); *Why the MXR Phase 90
  is a pedalboard classic* (the Trower 2 o'clock setting).
- **Dunlop M290 Phase 95 manual**: the same LFO's 0.125–10 Hz speed
  range and the Script switch's "removes feedback" behaviour.

## Layout

```
src/unfazed.dsp            the DSP (Faust, circuit equations and comments)
src/unfazed.cc             generated by dsp2cc (`make dsp`)
src/unfazed.h, uf_glue.h   port enum and the glue for the generated class
plugins/Unfazed/           DPF wrapper, cairo UI, artwork, baked wordmarks, presets
presets/unfazed.json       preset data (source of truth)
modgui/                    generated modgui (film strips + icon.html/CSS/TTL)
tests/                     LV2 harness, UI driver, modgui check, host shim
tools/                     modgui renderer, preset and wordmark generators
```

## Licence

GPL-2.0-or-later. The emulated circuit is MXR's; the Phase 90 and EVH
names belong to Dunlop / E.L.V.H. and are used only to describe what is
being emulated. Names, artwork and branding here are our own.
