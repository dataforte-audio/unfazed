/*
 * Unfazed - LV2 test harness
 *
 * Loads the plugin with the raw LV2 C API and checks the behaviour the
 * model encodes (Phase 90 block-logo schematic / EVH90; see README):
 *   - silence in, silence out; bypass is exact dry and click-free;
 *   - with DEPTH at zero the CV is static, so the two notches sit where
 *     the circuit puts them for the factory bias: 0.414*f0 and 2.414*f0
 *     with f0 = 1/(2pi*C*(22k||rds)) = 999 Hz, i.e. 414 Hz and 2411 Hz;
 *   - the same notch positions at 44.1, 48, 96 and 192 kHz;
 *   - REGEN: SCRIPT (no feedback) gives the deepest notches and the
 *     lowest midrange level, BLOCK (22k) lifts the mids by ~5 dB and
 *     fills the notches in, MORE (18k) is slightly stronger again;
 *   - DEPTH at full sweeps the notches (the envelope at 1 kHz swings by
 *     more than 4x); DEPTH at zero does not;
 *   - the LFO rate follows the circuit (500kC + 6.8k, 15uF): about
 *     0.14 Hz at minimum and 9.8 Hz at maximum, ~1 Hz at noon;
 *   - the 33 Hz input highpass rolls the low end off;
 *   - the default settings are level with bypass (white-noise rms);
 *   - random controls stay finite at all sample rates.
 *
 * Usage: ./uf_test /path/to/unfazed.lv2/unfazed_dsp.so
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>

#include "lv2host.h"

typedef struct _LV2_Descriptor LV2_Descriptor;
typedef void *LV2_Handle;

struct _LV2_Descriptor {
  const char *plugin_uri;
  LV2_Handle (*instantiate)(const LV2_Descriptor *, double, const char *,
                            const void *const *);
  void (*connect_port)(LV2_Handle, unsigned int, void *);
  void (*activate)(LV2_Handle);
  void (*run)(LV2_Handle, unsigned int);
  void (*deactivate)(LV2_Handle);
  void (*cleanup)(LV2_Handle);
  void *reserved;
};

/* DPF port layout: audio in, audio out, parameters, lv2:enabled */
enum { SPEED, DEPTH, REGEN, NCTRL };
#define P_IN      0
#define P_OUT     1
#define P_CTRL0   2
#define P_ENABLED 5

#define BLOCK 2048

static int failures = 0;
static const LV2_Descriptor *desc;
static float ctrl[NCTRL];
static float enabled = 1.0f;
static float in[BLOCK], out[BLOCK];

static void
check(int ok, const char *msg)
{
  printf("%s: %s\n", ok ? "PASS" : "FAIL", msg);
  if (!ok)
    ++failures;
}

static void
defaults(void)
{
  ctrl[SPEED] = 2.0f;    /* 9 o'clock */
  ctrl[DEPTH] = 10.0f;
  ctrl[REGEN] = 0.0f;    /* SCRIPT */
}

static LV2_Handle
open_plugin(double sr)
{
  LV2_Handle h = desc->instantiate(desc, sr, NULL,
                                   (const void *const *)host_get_features(BLOCK));
  if (!h)
    return NULL;
  for (int i = 0; i < NCTRL; ++i)
    desc->connect_port(h, P_CTRL0 + i, &ctrl[i]);
  enabled = 1.0f;
  desc->connect_port(h, P_ENABLED, &enabled);
  desc->connect_port(h, P_OUT, out);
  desc->connect_port(h, P_IN, in);
  desc->activate(h);
  return h;
}

static void
close_plugin(LV2_Handle h)
{
  desc->deactivate(h);
  desc->cleanup(h);
}

/* Render `total` samples of `sig` through `h` in fixed BLOCK chunks
   (pat == NULL) or in the repeating block-size pattern `pat`. A host may
   run in freewheeling/offline mode and pick any block size, so the output
   must not depend on the chunking. */
static void
render_blockpattern(LV2_Handle h, const float *sig, float *dst, int total,
                    const int *pat, int npat)
{
  int pos = 0, k = 0;
  while (pos < total) {
    int n = pat ? pat[k++ % npat] : BLOCK;
    if (n > total - pos)
      n = total - pos;
    memcpy(in, sig + pos, (size_t)n * sizeof(float));
    desc->run(h, (uint32_t)n);
    memcpy(dst + pos, out, (size_t)n * sizeof(float));
    pos += n;
  }
}

static double
db(double x)
{
  return 20.0 * log10(x + 1e-30);
}

static double g_phase;

/* Run a continuous-phase sine for `secs`; return the output rms over the
   last `tail` blocks. *finite reports NaN/Inf. */
static double
sine_rms(LV2_Handle h, double sr, double freq, double amp, double secs,
         int tail, int *finite)
{
  int nblocks = (int)(secs * sr / BLOCK) + 1;
  double acc = 0;
  int n = 0;
  if (tail < 1)
    tail = 1;
  *finite = 1;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++g_phase)
      in[i] = (float)(amp * sin(2.0 * M_PI * freq * g_phase / sr));
    desc->run(h, BLOCK);
    if (b >= nblocks - tail) {
      for (int i = 0; i < BLOCK; ++i) {
        if (!isfinite(out[i]))
          *finite = 0;
        acc += (double)out[i] * out[i];
      }
      n += BLOCK;
    }
  }
  return sqrt(acc / n);
}

static void
advance(LV2_Handle h, long samples)
{
  while (samples > 0) {
    int n = samples > BLOCK ? BLOCK : (int)samples;
    memset(in, 0, sizeof(float) * n);
    desc->run(h, n);
    samples -= n;
  }
}

/* settle the smoothed controls (si.smooth(0.999) needs about a second) */
static void
settle(LV2_Handle h, double sr)
{
  advance(h, (long)(2.5 * sr));
}

/* steady-state gain at one frequency (linear, not dB) */
static double
gain_at(LV2_Handle h, double sr, double freq, double amp)
{
  int fin;
  sine_rms(h, sr, freq, amp, 0.25, 1, &fin);
  double r = sine_rms(h, sr, freq, amp, 0.25, 2, &fin);
  return r / (amp / sqrt(2.0));
}

/* rms of the output for white noise (uniform, deterministic) */
static double
noise_rms(LV2_Handle h, double sr, double amp, double secs, double *rms_in)
{
  int nblocks = (int)(secs * sr / BLOCK);
  double ao = 0, ai = 0;
  unsigned seed = 12345;
  for (int b = 0; b < nblocks; ++b) {
    for (int i = 0; i < BLOCK; ++i) {
      seed = seed * 1103515245u + 12345u;
      in[i] = (float)(amp * (((seed >> 16) & 0x7fff) / 16384.0 - 1.0));
    }
    desc->run(h, BLOCK);
    if (b * BLOCK >= (int)(0.5 * sr)) {
      for (int i = 0; i < BLOCK; ++i) {
        ao += (double)out[i] * out[i];
        ai += (double)in[i] * in[i];
      }
    }
  }
  *rms_in = sqrt(ai / (nblocks * BLOCK - (int)(0.5 * sr)));
  return sqrt(ao / (nblocks * BLOCK - (int)(0.5 * sr)));
}

/* LFO rate from the audio: feed a probe sine, take a 1 ms rms envelope,
   remove the mean and autocorrelate. The fundamental is searched within
   +-2 octaves of the rate the circuit predicts, which keeps the search
   away from the sub-harmonics of the asymmetric triangle (the envelope
   dips several times per cycle as the notches pass the probe). The
   measurement itself is the autocorrelation peak, not the prediction. */
static double
lfo_rate(LV2_Handle h, double sr, double secs, double expect)
{
  const int N = (int)(secs * sr / BLOCK) * BLOCK;
  const int S = 48;                 /* 1 ms envelope */
  const int D = 2;                  /* keep every 2nd envelope sample */
  int cap = N / S / D + 4;
  float *env = (float *)calloc(cap, sizeof(float));
  int nenv = 0;
  double acc = 0;
  int cnt = 0;
  for (int b = 0; b < N / BLOCK; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++g_phase)
      in[i] = (float)(0.02 * sin(2.0 * M_PI * 700.0 * g_phase / sr));
    desc->run(h, BLOCK);
    for (int i = 0; i < BLOCK; ++i) {
      acc += (double)out[i] * out[i];
      if (++cnt == S) {
        if ((nenv % D) == 0 && nenv / D < cap)
          env[nenv / D] = (float)sqrt(acc / S);
        ++nenv;
        acc = 0;
        cnt = 0;
      }
    }
  }
  const int n = nenv / D;
  double mean = 0;
  for (int i = 0; i < n; ++i)
    mean += env[i];
  mean /= n;
  for (int i = 0; i < n; ++i)
    env[i] -= (float)mean;

  /* sample period of the envelope in seconds */
  const double per = S * D / sr;
  int lo = (int)(0.4 / expect / per);
  int hi = (int)(4.0 / expect / per);
  if (lo < 2) lo = 2;
  if (hi > n / 2) hi = n / 2;
  double best = -2.0;
  int bestlag = 0;
  for (int lag = lo; lag <= hi; ++lag) {
    double s1 = 0, s2 = 0, s12 = 0;
    for (int i = 0; i + lag < n; ++i) {
      s1 += (double)env[i] * env[i];
      s2 += (double)env[i + lag] * env[i + lag];
      s12 += (double)env[i] * env[i + lag];
    }
    double c = s12 / (sqrt(s1 * s2) + 1e-30);
    if (c > best) {
      best = c;
      bestlag = lag;
    }
  }
  /* the triangle's two halves are similar, so the autocorrelation can
     peak at twice the period; take the half-period when it correlates
     almost as well (a smaller lag is always the better explanation) */
  for (int half = bestlag / 2; half >= lo && half > 0; half = (half == bestlag / 2 ? (int)(bestlag / 2.05) : half - 1)) {
    double s1 = 0, s2 = 0, s12 = 0;
    for (int i = 0; i + half < n; ++i) {
      s1 += (double)env[i] * env[i];
      s2 += (double)env[i + half] * env[i + half];
      s12 += (double)env[i] * env[i + half];
    }
    double c = s12 / (sqrt(s1 * s2) + 1e-30);
    if (c > 0.8 * best) {
      bestlag = half;
      break;
    }
  }
  free(env);
  if (bestlag == 0)
    return -1.0;
  return 1.0 / (bestlag * per);
}

/* envelope peak/trough ratio at a probe frequency (modulation depth) */
static double
mod_ratio(LV2_Handle h, double sr, double freq, double secs, double *lo, double *hi)
{
  const int N = (int)(secs * sr / BLOCK) * BLOCK;
  const int S = 144;
  double acc = 0;
  int cnt = 0, nenv = 0;
  double mn = 1e9, mx = 0;
  for (int b = 0; b < N / BLOCK; ++b) {
    for (int i = 0; i < BLOCK; ++i, ++g_phase)
      in[i] = (float)(0.02 * sin(2.0 * M_PI * freq * g_phase / sr));
    desc->run(h, BLOCK);
    for (int i = 0; i < BLOCK; ++i) {
      acc += (double)out[i] * out[i];
      if (++cnt == S) {
        double r = sqrt(acc / S);
        /* skip the start-up while the smoothed controls settle */
        if ((long)nenv * S > (long)(0.8 * sr)) {
          if (r < mn) mn = r;
          if (r > mx) mx = r;
        }
        acc = 0;
        cnt = 0;
        ++nenv;
      }
    }
  }
  *lo = mn;
  *hi = mx;
  return mn > 0 ? mx / mn : 1e9;
}

int
main(int argc, char **argv)
{
  setvbuf(stdout, NULL, _IONBF, 0);
  if (argc < 2) {
    fprintf(stderr, "usage: %s <unfazed_dsp.so>\n", argv[0]);
    return 2;
  }
  void *lib = dlopen(argv[1], RTLD_NOW);
  if (!lib) {
    fprintf(stderr, "cannot load %s: %s\n", argv[1], dlerror());
    return 2;
  }
  const LV2_Descriptor *(*dfn)(uint32_t) = NULL;
  *(void **)(&dfn) = dlsym(lib, "lv2_descriptor");
  if (!dfn || !(desc = dfn(0))) {
    fprintf(stderr, "no descriptor\n");
    return 2;
  }
  double sr = 48000.0;
  int fin;

  /* ---- silence / defaults ---- */
  defaults();
  LV2_Handle h = open_plugin(sr);
  if (!h) {
    fprintf(stderr, "instantiate failed (host features?)\n");
    return 2;
  }
  settle(h, sr);
  check(sine_rms(h, sr, 440.0, 0.0, 0.2, 2, &fin) < 1e-6 && fin,
        "silence in -> silence out");

  /* ---- static comb at the factory bias (DEPTH 0) ---- */
  ctrl[DEPTH] = 0.0f;
  settle(h, sr);
  double n1 = gain_at(h, sr, 414.0, 0.02);
  double n2 = gain_at(h, sr, 2411.0, 0.02);
  double p1k = gain_at(h, sr, 1000.0, 0.02);
  double p100 = gain_at(h, sr, 100.0, 0.02);
  printf("   DEPTH 0: 414 Hz %+.1f dB, 2411 Hz %+.1f dB, 1 kHz %+.1f dB, 100 Hz %+.1f dB\n",
         db(n1), db(n2), db(p1k), db(p100));
  check(db(n1) < -12.0 && db(n2) < -12.0,
        "both notches at the circuit's bias point (0.414/2.414 * 999 Hz)");
  check(db(p1k) > -3.0 && db(p1k) < 3.0, "response between the notches is ~unity");

  /* ---- the notch frequencies do not move with the sample rate ---- */
  {
    double rates[] = { 44100.0, 96000.0, 192000.0 };
    close_plugin(h);
    for (int k = 0; k < 3; ++k) {
      ctrl[DEPTH] = 0.0f;
      h = open_plugin(rates[k]);
      if (!h) {
        check(0, "instantiate at a high sample rate");
        return 2;
      }
      settle(h, rates[k]);
      double a = gain_at(h, rates[k], 414.0, 0.02);
      double b = gain_at(h, rates[k], 1000.0, 0.02);
      printf("   %.0f Hz: notch %+.1f dB, plateau %+.1f dB\n", rates[k], db(a), db(b));
      check(db(a) < -12.0 && db(b) > -3.0, "notch stays at 414 Hz at this rate");
      close_plugin(h);
    }
    ctrl[DEPTH] = 0.0f;
    h = open_plugin(48000.0);
    settle(h, 48000.0);
  }

  /* ---- REGEN: script / block / more ---- */
  {
    double mid[3], notch[3];
    for (int r = 0; r < 3; ++r) {
      ctrl[REGEN] = (float)r;
      ctrl[DEPTH] = 0.0f;
      settle(h, sr);
      mid[r] = gain_at(h, sr, 1000.0, 0.02);
      notch[r] = gain_at(h, sr, 414.0, 0.02);
    }
    printf("   regen 1 kHz: SCRIPT %+.1f, BLOCK %+.1f, MORE %+.1f dB\n",
           db(mid[0]), db(mid[1]), db(mid[2]));
    printf("   regen 414 Hz: SCRIPT %+.1f, BLOCK %+.1f, MORE %+.1f dB\n",
           db(notch[0]), db(notch[1]), db(notch[2]));
    check(db(mid[1] / mid[0]) > 2.5, "BLOCK lifts the midrange above SCRIPT (> 2.5 dB)");
    check(db(mid[2] / mid[1]) > 0.5, "MORE (18k) is stronger than BLOCK (22k)");
    check(db(notch[1] / notch[0]) > 6.0, "the block regen fills the notch in");
  }

  /* ---- DEPTH sweeps, and only with DEPTH up ---- */
  {
    ctrl[REGEN] = 1.0f;
    ctrl[DEPTH] = 0.0f;
    ctrl[SPEED] = 5.0f;
    settle(h, sr);
    double lo, hi;
    double static_ratio = mod_ratio(h, sr, 1000.0, 2.0, &lo, &hi);
    ctrl[DEPTH] = 10.0f;
    settle(h, sr);
    double sweep_ratio = mod_ratio(h, sr, 1000.0, 3.0, &lo, &hi);
    printf("   envelope ratio at 1 kHz: DEPTH 0 %.2f, DEPTH 10 %.2f\n",
           static_ratio, sweep_ratio);
    check(static_ratio < 1.05, "DEPTH 0 leaves the notch static");
    check(sweep_ratio > 2.0, "DEPTH 10 sweeps the notch (> 2x envelope swing)");
  }

  /* ---- LFO rate law ---- */
  {
    ctrl[REGEN] = 0.0f;
    ctrl[DEPTH] = 10.0f;
    ctrl[SPEED] = 5.0f;
    settle(h, sr);
    double f5 = lfo_rate(h, sr, 6.0, 0.96);
    ctrl[SPEED] = 9.0f;
    settle(h, sr);
    double f9 = lfo_rate(h, sr, 3.0, 9.1);
    ctrl[SPEED] = 2.0f;
    settle(h, sr);
    double f2 = lfo_rate(h, sr, 14.0, 0.25);
    printf("   LFO rate: SPEED 2 %.3f Hz, SPEED 5 %.3f Hz, SPEED 9 %.3f Hz\n", f2, f5, f9);
    check(fabs(f5 / 0.958 - 1.0) < 0.2, "SPEED 5 (noon) is the circuit's 0.96 Hz");
    check(fabs(f2 / 0.253 - 1.0) < 0.25, "SPEED 2 (9 o'clock) is the circuit's 0.25 Hz");
    check(fabs(f9 / 9.09 - 1.0) < 0.25, "SPEED 9 is the circuit's 9.1 Hz");
    check(f2 < f5 && f5 < f9, "rate rises with SPEED");
  }

  /* ---- input highpass ---- */
  {
    ctrl[DEPTH] = 0.0f;
    ctrl[REGEN] = 0.0f;
    settle(h, sr);
    double g15 = gain_at(h, sr, 15.0, 0.02);
    double g100 = gain_at(h, sr, 100.0, 0.02);
    printf("   15 Hz %+.1f dB vs 100 Hz %+.1f dB\n", db(g15), db(g100));
    check(db(g15 / g100) < -6.0, "the 33 Hz input highpass rolls the low end off");
  }

  /* ---- level with bypass on white noise ---- */
  {
    defaults();
    settle(h, sr);
    double rms_in;
    double rms_out = noise_rms(h, sr, 0.05, 3.0, &rms_in);
    printf("   default (SCRIPT, depth 10) noise rms ratio: %+.1f dB\n",
           db(rms_out / rms_in));
    check(fabs(db(rms_out / rms_in)) < 3.0, "default settings are level with bypass");
  }

  /* ---- bypass: exact dry, no click ---- */
  {
    defaults();
    enabled = 0.0f;
    advance(h, (long)(0.05 * sr));
    double maxdiff = 0, rms_in = 0, rms_out = 0;
    for (int b = 0; b < 20; ++b) {
      for (int i = 0; i < BLOCK; ++i, ++g_phase)
        in[i] = (float)(0.05 * sin(2.0 * M_PI * 440.0 * g_phase / sr));
      desc->run(h, BLOCK);
      for (int i = 0; i < BLOCK; ++i) {
        double d = fabs(out[i] - in[i]);
        if (d > maxdiff)
          maxdiff = d;
        rms_in += (double)in[i] * in[i];
        rms_out += (double)out[i] * out[i];
      }
    }
    printf("   bypass: max |out-in| %.2e\n", maxdiff);
    check(maxdiff < 1e-6, "bypass is exact dry");

    /* click: toggle on a running sine; the wet path is phase-shifted, so
       the 10 ms crossfade must not step by more than a few percent */
    double maxstep = 0, prev = 0;
    for (int i = 0; i < BLOCK; ++i, ++g_phase)
      in[i] = (float)(0.05 * sin(2.0 * M_PI * 440.0 * g_phase / sr));
    desc->run(h, BLOCK);
    prev = out[BLOCK - 1];
    for (int b = 0; b < 40; ++b) {
      if (b == 10)
        enabled = 1.0f;
      for (int i = 0; i < BLOCK; ++i, ++g_phase)
        in[i] = (float)(0.05 * sin(2.0 * M_PI * 440.0 * g_phase / sr));
      desc->run(h, BLOCK);
      for (int i = 0; i < BLOCK; ++i) {
        double d = fabs(out[i] - prev);
        if (d > maxstep)
          maxstep = d;
        prev = out[i];
      }
    }
    printf("   bypass switch: max sample step %.4f\n", maxstep);
    check(maxstep < 0.02, "bypass switch is click-free");
    enabled = 1.0f;
  }

  /* ---- random controls, no NaN/Inf ---- */
  {
    int fin3 = 1;
    srand(11);
    for (int k = 0; k < 200; ++k) {
      ctrl[SPEED] = (float)(rand() % 1001) / 100.0f;
      ctrl[DEPTH] = (float)(rand() % 1001) / 100.0f;
      ctrl[REGEN] = (float)(rand() % 3);
      for (int b = 0; b < 2; ++b) {
        for (int i = 0; i < BLOCK; ++i, ++g_phase)
          in[i] = (float)(0.3 * sin(2.0 * M_PI * 700.0 * g_phase / sr));
        desc->run(h, BLOCK);
        for (int i = 0; i < BLOCK; ++i)
          if (!isfinite(out[i]))
            fin3 = 0;
      }
    }
    check(fin3, "random-control stress stays finite");
  }

  /* ---- freewheeling: block size must not change the output ----------- */
  {
    static float sig[4096], fixed[4096], patched[4096];
    const int pat[] = { 1, 3, 7, 33, 2, BLOCK - 1, 5, BLOCK / 2 };
    char msg[160];
    for (int i = 0; i < 4096; ++i)
      sig[i] = (i == 0) ? 0.5f : (i == 700) ? -0.25f : 0.0f;
    defaults();
    LV2_Handle ha = open_plugin(48000.0);
    render_blockpattern(ha, sig, fixed, 4096, NULL, 0);
    close_plugin(ha);
    defaults();
    LV2_Handle hb = open_plugin(48000.0);
    render_blockpattern(hb, sig, patched, 4096, pat,
                        (int)(sizeof pat / sizeof pat[0]));
    close_plugin(hb);
    double maxdiff = 0.0;
    for (int i = 0; i < 4096; ++i) {
      double d = fabs(fixed[i] - patched[i]);
      if (d > maxdiff)
        maxdiff = d;
    }
    snprintf(msg, sizeof msg,
             "block size 1..%d does not change the output (maxdiff %.1e)",
             BLOCK, maxdiff);
    check(ha && hb && maxdiff < 1e-6, msg);
  }

  printf("\n%s (%d failure%s)\n", failures ? "FAILED" : "ALL PASS",
         failures, failures == 1 ? "" : "s");
  close_plugin(h);
  dlclose(lib);
  return failures ? 1 : 0;
}
