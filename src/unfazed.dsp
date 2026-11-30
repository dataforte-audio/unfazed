declare id "unfazed";
declare name "Unfazed";
declare category "Modulation";
declare author "Dataforte";
declare license "GPL-2.0-or-later";
declare description "Four-stage JFET phaser after the MXR Phase 90 / EVH90: TL072 input buffer, four matched-2N5952 allpass stages (47n with 22k in parallel with the JFET), a Schmitt-trigger RC triangle LFO (500kC SPEED, 15uF timing cap, 3.9M to the reference), the dry/wet PNP mixer and the block-logo regen resistor into the second summing node. REGEN switches the feedback resistor (open = script logo, 22k = block logo, 18k = hotter); DEPTH scales the LFO swing at the FET gates. Controls are pot positions 0..10 as on the pedal.";

import("stdfaust.lib");

// ====================================================================
//  Signal level mapping
// ====================================================================
// 1.0 full scale <-> 1 V at the pedal input and output. The audio path
// is AC coupled and biased at the 5.1 V zener reference; only the
// signal is modelled (Vref = AC ground).
VIN = 1.0;

// ====================================================================
//  Circuit constants (Phase 90 block-logo circuit, modern part values
//  per the Aion FX Zenith trace)
// ====================================================================

// --- input buffer ---------------------------------------------------
// R1 10k, C1 10n, R2 470k to Vref: first-order highpass and divider.
R1_IN  = 10e3;
C1_IN  = 10e-9;
R2_IN  = 470e3;
F_IN_HP = 1/(2*ma.PI*C1_IN*(R1_IN+R2_IN));   // 33.2 Hz
K_IN    = R2_IN/(R1_IN+R2_IN);               // 0.979

// --- phase-shift stage (x4) -----------------------------------------
// op-amp inverting gain R4/R3 = 10k/10k, RC network at the + input:
// C2 47n into the parallel pair R5 22k || JFET.
R_ST_IN = 10e3;      // R3, R6, R9, R12
R_ST_FB = 10e3;      // R4, R7, R10, R13
R_PAR   = 22e3;      // R5, R8, R11, R14 (24k on some production runs)
C_ST    = 47e-9;     // C2..C5

// --- regen (block-logo feedback) ------------------------------------
// R16 22k from the last stage output into the second stage's summing
// node; 18k = the hotter "position II"; open = script logo.
R_REGEN_BLOCK = 22e3;
R_REGEN_MORE  = 18e3;

// --- output mixer (PNP 2N4125 / 2N3906) ------------------------------
// DRY and WET each through 150k into the base, 150k from collector to
// base (the gain trim), 56k collector load: an inverting summer of
// -R19/150k per input. C6 47n with the output network: 22 Hz.
R_MIX_IN = 150e3;
R_MIX_FB = 150e3;
F_OUT_HP = 22.0;

// The internal MIX/level trim of the original (200k pot in RG Keen's
// schematic) is set so the default setting (SCRIPT, full depth) is level
// with bypass on white noise; BLOCK and MORE sit about 2-2.7 dB above it
// because the regen path adds gain. See README.
OUT_TRIM = 0.540;

// --- JFET (2N5952 matched quad) -------------------------------------
// Vgs(off) -2.3 V, Idss 6 mA (Aion measured -2.21..-2.35 V on a
// block-logo quad; PedalPCB's units had Idss 4.7-4.8 mA).
VP   = -2.3;
IDSS = 6e-3;
BETA = IDSS/(VP*VP);

// --- bias and control voltage ---------------------------------------
// The 250k BIAS trim sets the window; the CV divider (1M in series
// with the trim's low impedance, 3.9M from the timing cap) attenuates
// the triangle from 1.9 Vpp at the cap to 0.30 Vpp at the gates
// (measured by viva-analog). The trim sits where a properly set-up
// Phase 90 sweeps without driving the JFET to either extreme (Rob
// Strand): notches run from about 170 Hz / 1.1 kHz to 890 Hz / 4.8 kHz.
VGS_CENTER = -2.19;
CV_PP      = 0.30;

// --- LFO (Schmitt trigger + RC integrator) --------------------------
// TL022/TL061 on 9 V: output limits, + input divider R19 150k /
// R21 470k, timing cap C10 15uF, R22 3.9M to Vref. SPEED is a 500kC
// (reverse audio) pot with about 6.8k residual resistance: 0.14 Hz at
// minimum, 9.8 Hz at maximum (Dunlop quotes 0.125-10 Hz for the same
// LFO in the Phase 95).
VREF  = 5.1;
VHI   = 8.3;
VLO   = 0.7;
K_HYS = 150.0/(150.0+470.0);
C10   = 15e-6;
R22   = 3.9e6;
R_SPEED_SERIES = 6.8e3;
R_SPEED_POT    = 500e3;

// ====================================================================
//  Controls (pot positions 0..10 = fraction of clockwise travel)
// ====================================================================
speed = hslider("speed[name:SPEED]", 2.0, 0.0, 10.0, 0.01) : si.smooth(0.999);
depth = hslider("depth[name:DEPTH]", 10.0, 0.0, 10.0, 0.01) : si.smooth(0.999);
regen = nentry("regen[name:REGEN]", 0, 0, 2, 1);

// ====================================================================
//  Helpers
// ====================================================================
// reverse-audio taper, approximated by (1-x)^3 (see README)
ctap(x) = pow(1.0-x, 3.0);

// TPT conductance of the 47n capacitor and of the 22k resistor
gc   = 2.0*C_ST*ma.SR;
gpar = 1.0/R_PAR;

// --- LFO ------------------------------------------------------------
thr_hi = VREF + (VHI-VREF)*K_HYS;
thr_lo = VREF + (VLO-VREF)*K_HYS;
lfo_mid = 0.5*(thr_hi+thr_lo);
rser = R_SPEED_SERIES + R_SPEED_POT*ctap(aa.clip(0.0, 1.0, speed/10.0));
tau  = C10*(rser*R22)/(rser+R22);
ainf_hi = (VHI/rser + VREF/R22)/(1.0/rser + 1.0/R22);
ainf_lo = (VLO/rser + VREF/R22)/(1.0/rser + 1.0/R22);

// charge/discharge the timing cap towards the op-amp output
lfo_next(A, out) = A + (select2(out > lfo_mid, ainf_lo, ainf_hi) - A)
                       *(1.0 - exp(-1.0/(ma.SR*tau)));

// hysteresis: flip at the threshold that depends on the current state
lfo_out(A, out) = select2(out > lfo_mid,
                          select2(A <= thr_lo, out, VHI),
                          select2(A >= thr_hi, out, VLO));

// gate-source voltage: bias trim + DEPTH * (triangle, scaled to 0.3 Vpp)
vgs_of(A) = VGS_CENTER
          + (depth/10.0)*(0.5*CV_PP)*(A - lfo_mid)/(0.5*(thr_hi-thr_lo));

// --- JFET as a voltage-controlled resistor --------------------------
// Linear-region channel with the current limited at the pinch-off
// value:  Id = Isat*tanh(2*Vds/(Vgs-Vp)),  Isat = beta*(Vgs-Vp)^2.
// The slope at Vds = 0 is the textbook 2*beta*(Vgs-Vp) (rds), and
// (Vgs-Vp)/2 is the voltage at which the current peaks, which is why
// the pedal's headroom is only around 100 mVpp.
dv_of(vgs)  = max(vgs - VP, 1e-6);
g0_of(dv)   = 2.0*BETA*dv;
isat_of(dv) = BETA*dv*dv;

// Solve the + input node for its voltage:
//   gc*(vp - vin) - ieq + gpar*vp + Id(vp) = 0
// Two Newton steps from the linear solution (the node conductance is
// dominated by gc, so this converges far below the audio noise floor).
vp_new(vin, ieq, dv, g0, isat) = vp2 with {
    gtot = gc + gpar;
    rhs  = gc*vin + ieq;
    vp0  = rhs/gtot;
    t1   = ma.tanh(2.0*vp0/dv);
    f1   = gtot*vp0 + isat*t1 - rhs;
    d1   = gtot + g0*(1.0 - t1*t1);
    vp1  = vp0 - f1/d1;
    t2   = ma.tanh(2.0*vp1/dv);
    f2   = gtot*vp1 + isat*t2 - rhs;
    d2   = gtot + g0*(1.0 - t2*t2);
    vp2  = vp1 - f2/d2;
};

// regen gain into the second stage's summing node (R7/R16)
k_regen = select2(regen < 0.5,
                  select2(regen < 1.5, R_ST_FB/R_REGEN_MORE, R_ST_FB/R_REGEN_BLOCK),
                  0.0);

// ====================================================================
//  Audio path
// ====================================================================
// One recursion carries the LFO state (A, out), the four stage states
// (the TPT capacitor current, one per stage) and the one-sample
// delayed regen. That delay is physical (the feedback travels through
// the op-amps) and it lets faust schedule the loop.
step(A, out, ie0, ie1, ie2, ie3, fb, x) = (An, outn, ie0n, ie1n, ie2n, ie3n, y3, y)
with {
    // --- LFO and gate voltage (initialised by an impulse) ----------
    init = 1.0 - (1.0 : mem);
    An   = select2(init > 0.5, lfo_next(A, out), VREF);
    outn = select2(init > 0.5, lfo_out(An, out), VHI);
    vgs  = vgs_of(An);
    dv   = dv_of(vgs);
    g0   = g0_of(dv);
    isat = isat_of(dv);

    // --- input buffer (highpass, then the 470k/10k divider) --------
    dry = K_IN*fi.highpass(1, F_IN_HP, x);

    // --- four allpass stages ---------------------------------------
    vp0  = vp_new(dry, ie0, dv, g0, isat);
    y0   = 2.0*vp0 - dry;
    ie0n = 2.0*gc*(vp0 - dry) - ie0;

    vp1  = vp_new(y0, ie1, dv, g0, isat);
    y1   = 2.0*vp1 - y0 + k_regen*(vp1 - fb);
    ie1n = 2.0*gc*(vp1 - y0) - ie1;

    vp2  = vp_new(y1, ie2, dv, g0, isat);
    y2   = 2.0*vp2 - y1;
    ie2n = 2.0*gc*(vp2 - y1) - ie2;

    vp3  = vp_new(y2, ie3, dv, g0, isat);
    y3   = 2.0*vp3 - y2;
    ie3n = 2.0*gc*(vp3 - y2) - ie3;

    // --- PNP mixer: inverting summer of dry and wet ----------------
    // note: faust 2.85 mis-compiles a unary minus on a sum that
    // contains a recursively fed signal (it splits the loop and turns
    // the sign into a spurious second input); write 0.0 - (...)
    mix = 0.0 - (R_MIX_FB/R_MIX_IN)*(dry + y3);

    // --- output highpass and the internal level trim ---------------
    y = OUT_TRIM*fi.highpass(1, F_OUT_HP, mix);
};

// states first (fed back by ~), audio input last
process = step ~ (_,_,_,_,_,_,_)
          : (!,! ,! ,! ,! ,! ,! ,_);
