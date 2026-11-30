/*
 * Unfazed - pedal artwork, drawn with cairo.
 *
 * Shared by the scalable plugin UI (UIUnfazed.cpp) and by the modgui
 * renderer (tools/render_modgui.cpp), so the desktop GUI and the
 * modgui look the same. Everything is drawn in a fixed design
 * space of W x H units; callers scale the cairo context.
 *
 * The layout recalls the little orange four-stage phaser this plugin
 * emulates, repainted in our own diagonal-stripe scheme: cream body
 * with orange and black bands, a black control panel, cream knobs, a
 * three-position REGEN switch and a black tread plate that doubles as
 * the footswitch. Names and branding are our own; the stripes are our
 * own pattern, not the signature-guitar artwork.
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <cairo.h>
#include <cmath>
#include <cstring>

#include "BrandPath.hpp"
#include "MakerPath.hpp"

namespace uf_art {

constexpr double W = 320.0;
constexpr double H = 540.0;

// ---- palette ---------------------------------------------------------
struct RGB { double r, g, b; };
constexpr RGB kCream       { 0.933, 0.906, 0.831 };
constexpr RGB kCreamDark   { 0.816, 0.784, 0.702 };
constexpr RGB kOrange      { 0.804, 0.302, 0.086 };
constexpr RGB kOrangeDark  { 0.612, 0.208, 0.043 };
constexpr RGB kBlack       { 0.086, 0.078, 0.078 };
constexpr RGB kPanelTop    { 0.075, 0.078, 0.090 };
constexpr RGB kPanelBottom { 0.035, 0.037, 0.045 };
constexpr RGB kInk         { 0.945, 0.925, 0.867 };   // cream print
constexpr RGB kSoft        { 0.70, 0.68, 0.64 };

// ---- control layout --------------------------------------------------
enum Kind { kKnob, kToggle, kFootswitch };

struct Control {
    int    param;      // DPF parameter index
    Kind   kind;
    double x, y;       // centre
    double r;          // hit radius (knobs)
    double w, h;       // hit box (toggles, footswitch), centred on x, y
    double min, max;
};

// parameter indices (mirrors DistrhoPluginInfo.h)
enum { P_SPEED, P_DEPTH, P_REGEN, P_BYPASS, P_COUNT };

// Positions are snapped so that every modgui element (centre minus half
// its film box) lands on a whole CSS pixel (1.25 design units): browsers
// place backgrounds at fractional offsets with sub-pixel blur otherwise.
// tools/render_modgui.cpp refuses to generate fractional positions.
constexpr double KNOB_Y = 142.5, KNOB_R = 27.0;
constexpr double KX[2] = { 90.0, 230.0 };
constexpr double SW_X = 160.0, SW_Y = 230.0;
constexpr double LED_X = 160.0, LED_Y = 45.0;
constexpr double FOOT_X = 160.0, FOOT_Y = 460.0, FOOT_W = 150.0, FOOT_H = 100.0;

constexpr Control kControls[] = {
    { P_SPEED,   kKnob,       KX[0], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_DEPTH,   kKnob,       KX[1], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_REGEN,   kToggle,     SW_X,  SW_Y,   0,      46, 18, 0, 2 },
    { P_BYPASS,  kFootswitch, FOOT_X, FOOT_Y, 0, FOOT_W, FOOT_H, 0, 1 },
};
constexpr int kNumControls = sizeof(kControls) / sizeof(kControls[0]);

struct State {
    float value[P_COUNT] = { 2.0f, 10.0f, 0.0f, 0.0f };
};

// ---- helpers ---------------------------------------------------------
inline void set(cairo_t* cr, const RGB& c, double a = 1.0)
{
    cairo_set_source_rgba(cr, c.r, c.g, c.b, a);
}

inline void rounded_rect(cairo_t* cr, double x, double y, double w, double h,
                         double rtl, double rtr, double rbr, double rbl)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - rtr, y + rtr, rtr, -M_PI / 2, 0);
    cairo_arc(cr, x + w - rbr, y + h - rbr, rbr, 0, M_PI / 2);
    cairo_arc(cr, x + rbl, y + h - rbl, rbl, M_PI / 2, M_PI);
    cairo_arc(cr, x + rtl, y + rtl, rtl, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

enum Align { kLeft, kCenter, kRight };

// Draw text with its baseline at y. maxw squeezes it to fit; fitw stretches
// or squeezes it to exactly fitw.
inline void text(cairo_t* cr, const char* s, double x, double y, double size,
                 const RGB& c, Align align = kCenter, bool bold = true,
                 const char* family = "DejaVu Sans Condensed",
                 double maxw = 0.0, double fitw = 0.0,
                 cairo_font_slant_t slant = CAIRO_FONT_SLANT_NORMAL)
{
    cairo_save(cr);
    cairo_select_font_face(cr, family, slant,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    double sx = 1.0;
    if (fitw > 0.0 && e.x_advance > 0.0)
        sx = fitw / e.x_advance;
    else if (maxw > 0.0 && e.x_advance > maxw)
        sx = maxw / e.x_advance;
    const double w = e.x_advance * sx;
    double x0 = x;
    if (align == kCenter) x0 = x - w / 2;
    else if (align == kRight) x0 = x - w;
    cairo_translate(cr, x0, y);
    cairo_scale(cr, sx, 1.0);
    cairo_move_to(cr, 0, 0);
    set(cr, c);
    cairo_show_text(cr, s);
    cairo_restore(cr);
    cairo_new_path(cr);
}

// Letter-spaced text: draws each character with extra advance.
inline void spaced(cairo_t* cr, const char* s, double x, double y, double size,
                   double tracking, const RGB& c, bool bold = true,
                   const char* family = "DejaVu Sans Condensed")
{
    cairo_save(cr);
    cairo_select_font_face(cr, family, CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    const double total = e.x_advance + tracking * (std::strlen(s) - 1);
    double cx = x - total / 2;
    set(cr, c);
    for (const char* p = s; *p; ++p) {
        char b[2] = { *p, 0 };
        cairo_text_extents(cr, b, &e);
        cairo_move_to(cr, cx, y);
        cairo_show_text(cr, b);
        cx += e.x_advance + tracking;
    }
    cairo_restore(cr);
    cairo_new_path(cr);
}

// 0..1 -> angle (radians, cairo convention), 7 o'clock .. 5 o'clock
inline double knob_angle(double norm)
{
    const double deg = -150.0 + 300.0 * norm;
    return (deg - 90.0) * M_PI / 180.0;
}

inline cairo_pattern_t* body_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 0, 0, H);
    cairo_pattern_add_color_stop_rgb(g, 0, kCream.r, kCream.g, kCream.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kCreamDark.r, kCreamDark.g, kCreamDark.b);
    return g;
}

inline cairo_pattern_t* orange_gradient(double y0, double y1)
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, y0, 0, y1);
    cairo_pattern_add_color_stop_rgb(g, 0, kOrange.r, kOrange.g, kOrange.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kOrangeDark.r, kOrangeDark.g, kOrangeDark.b);
    return g;
}

inline cairo_pattern_t* panel_gradient()
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, 12, 0, 262);
    cairo_pattern_add_color_stop_rgb(g, 0, kPanelTop.r, kPanelTop.g, kPanelTop.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kPanelBottom.r, kPanelBottom.g, kPanelBottom.b);
    return g;
}

// ---- the paint job ---------------------------------------------------
// Our own diagonal-stripe scheme: cream base, orange and black bands
// crossing the body at 40 degrees, painted with slightly irregular
// widths. Drawn in a rotated frame and clipped to the enclosure.
inline void stripes(cairo_t* cr)
{
    struct Band { double y, w; int colour; };
    static const Band kBands[] = {
        { -205.0, 46.0, 1 },   // orange
        { -140.0, 26.0, 2 },   // black
        {  -72.0, 58.0, 1 },
        {   -6.0, 20.0, 2 },
        {   66.0, 38.0, 1 },
        {  128.0, 30.0, 2 },
        {  196.0, 62.0, 1 },
    };
    cairo_save(cr);
    rounded_rect(cr, 1, 1, W - 2, H - 2, 11, 11, 11, 11);
    cairo_clip(cr);
    cairo_translate(cr, W / 2, H / 2);
    cairo_rotate(cr, -40.0 * M_PI / 180.0);
    for (const Band& b : kBands) {
        cairo_new_path(cr);
        cairo_rectangle(cr, -520, b.y - b.w / 2, 1040, b.w);
        if (b.colour == 1) {
            cairo_pattern_t* g = orange_gradient(b.y - b.w / 2, b.y + b.w / 2);
            cairo_set_source(cr, g);
            cairo_fill(cr);
            cairo_pattern_destroy(g);
        } else {
            cairo_set_source_rgb(cr, kBlack.r, kBlack.g, kBlack.b);
            cairo_fill(cr);
        }
    }
    cairo_restore(cr);
}

// ---- parts -----------------------------------------------------------
inline void screw(cairo_t* cr, double x, double y, double r, bool dark = false)
{
    cairo_new_path(cr);
    cairo_pattern_t* g = cairo_pattern_create_radial(x - r * 0.4, y - r * 0.4, r * 0.1, x, y, r);
    if (dark) {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.55, 0.55, 0.55);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.20, 0.20, 0.20);
    } else {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.92, 0.92, 0.90);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.45, 0.45, 0.43);
    }
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.6);
    cairo_set_line_width(cr, 0.6);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, r * 0.28);
    cairo_move_to(cr, x - r * 0.6, y - r * 0.15); cairo_line_to(cr, x + r * 0.6, y + r * 0.15);
    cairo_move_to(cr, x - r * 0.15, y + r * 0.6); cairo_line_to(cr, x + r * 0.15, y - r * 0.6);
    cairo_stroke(cr);
}

// Cream "vintage" knob: dark base ring, cream top face, black pointer
// line, lit from the top left (the lighting does not rotate).
inline void cream_knob(cairo_t* cr, double cx, double cy, double r, double norm)
{
    const double a = knob_angle(norm);
    cairo_new_path(cr);

    // cast shadow
    cairo_pattern_t* sh = cairo_pattern_create_radial(cx + r * 0.14, cy + r * 0.20, r * 0.75,
                                                      cx + r * 0.14, cy + r * 0.20, r * 1.3);
    cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.45);
    cairo_pattern_add_color_stop_rgba(sh, 1, 0, 0, 0, 0.0);
    cairo_arc(cr, cx + r * 0.14, cy + r * 0.20, r * 1.3, 0, 2 * M_PI);
    cairo_set_source(cr, sh);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    // base ring
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* sk = cairo_pattern_create_linear(cx - r * 0.8, cy - r, cx + r, cy + r);
    cairo_pattern_add_color_stop_rgb(sk, 0, 0.30, 0.30, 0.30);
    cairo_pattern_add_color_stop_rgb(sk, 0.5, 0.12, 0.12, 0.12);
    cairo_pattern_add_color_stop_rgb(sk, 1, 0.04, 0.04, 0.04);
    cairo_set_source(cr, sk);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(sk);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.85);
    cairo_set_line_width(cr, r * 0.05);
    cairo_stroke(cr);

    // cream top face
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.82, 0, 2 * M_PI);
    cairo_pattern_t* f = cairo_pattern_create_radial(cx - r * 0.32, cy - r * 0.40, r * 0.05,
                                                     cx, cy, r * 0.85);
    cairo_pattern_add_color_stop_rgb(f, 0, 0.98, 0.96, 0.91);
    cairo_pattern_add_color_stop_rgb(f, 0.6, 0.91, 0.88, 0.81);
    cairo_pattern_add_color_stop_rgb(f, 1, 0.74, 0.71, 0.64);
    cairo_set_source(cr, f);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(f);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
    cairo_set_line_width(cr, r * 0.03);
    cairo_stroke(cr);

    // black pointer line, centre to near the edge
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.10);
    cairo_set_source_rgb(cr, 0.10, 0.10, 0.10);
    cairo_move_to(cr, cx + r * 0.14 * cos(a), cy + r * 0.14 * sin(a));
    cairo_line_to(cr, cx + r * 0.80 * cos(a), cy + r * 0.80 * sin(a));
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
}

// Slide switch with `steps` positions (2 or 3); thumb at the given step.
inline void slide_switch(cairo_t* cr, double cx, double cy, int pos, int steps = 3)
{
    const double w = 46, h = 16;
    cairo_new_path(cr);
    rounded_rect(cr, cx - w / 2, cy - h / 2, w, h, 3, 3, 3, 3);
    cairo_set_source_rgb(cr, 0.09, 0.09, 0.10);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.35);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);
    // travel ticks
    cairo_set_source_rgba(cr, 1, 1, 1, 0.22);
    cairo_set_line_width(cr, 0.7);
    for (int i = 0; i < steps; ++i) {
        const double tx = cx - (w / 2 - 10) + i * (w - 20) / double(steps - 1);
        cairo_move_to(cr, tx, cy + h / 2 - 3.0);
        cairo_line_to(cr, tx, cy + h / 2 - 1.0);
    }
    cairo_stroke(cr);
    const double tw = steps > 2 ? 15.0 : 18.0, th = 13;
    const double travel = (w - 20) - (steps > 2 ? tw : 0);
    const double tx = cx - travel / 2 + (pos / double(steps - 1)) * travel - tw / 2 + (steps > 2 ? tw / 2 : 0);
    cairo_pattern_t* g = cairo_pattern_create_linear(tx, cy - th / 2, tx, cy + th / 2);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.96, 0.95, 0.92);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.66, 0.64, 0.59);
    rounded_rect(cr, tx, cy - th / 2, tw, th, 2, 2, 2, 2);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
    cairo_set_line_width(cr, 0.8);
    for (int i = 0; i < 3; ++i) {
        const double lx = tx + 4.0 + i * 3.0;
        cairo_move_to(cr, lx, cy - th / 2 + 3);
        cairo_line_to(cr, lx, cy + th / 2 - 3);
    }
    cairo_stroke(cr);
}

// Black tread plate that is also the footswitch.
inline void tread(cairo_t* cr, bool down)
{
    cairo_new_path(cr);
    const double x = FOOT_X - FOOT_W / 2, y = FOOT_Y - FOOT_H / 2;
    rounded_rect(cr, x, y + (down ? 1.0 : 0.0), FOOT_W, FOOT_H, 8, 8, 8, 8);
    cairo_pattern_t* g = cairo_pattern_create_linear(x, y, x, y + FOOT_H);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.11, 0.11, 0.12);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.045, 0.045, 0.05);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    // inner bevel
    rounded_rect(cr, x + 3, y + 3, FOOT_W - 6, FOOT_H - 6, 6, 6, 6, 6);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
    cairo_set_line_width(cr, 0.9);
    cairo_stroke(cr);
    // fine diamond tread pattern
    cairo_save(cr);
    rounded_rect(cr, x + 3, y + 3, FOOT_W - 6, FOOT_H - 6, 6, 6, 6, 6);
    cairo_clip(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.045);
    cairo_set_line_width(cr, 0.7);
    for (double d = -FOOT_H; d < FOOT_W + FOOT_H; d += 7.0) {
        cairo_move_to(cr, x + d, y);
        cairo_line_to(cr, x + d + FOOT_H, y + FOOT_H);
        cairo_move_to(cr, x + d, y + FOOT_H);
        cairo_line_to(cr, x + d + FOOT_H, y);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
}

// Blue status LED (the signature pedal's indicator colour).
inline void led(cairo_t* cr, double cx, double cy, bool lit)
{
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 5.5, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.16, 0.18, 0.22);
    cairo_fill(cr);
    if (lit) {
        cairo_pattern_t* glow = cairo_pattern_create_radial(cx, cy, 2, cx, cy, 15);
        cairo_pattern_add_color_stop_rgba(glow, 0, 0.30, 0.55, 1.0, 0.55);
        cairo_pattern_add_color_stop_rgba(glow, 1, 0.30, 0.55, 1.0, 0.0);
        cairo_arc(cr, cx, cy, 15, 0, 2 * M_PI);
        cairo_set_source(cr, glow);
        cairo_fill(cr);
    }
    cairo_pattern_t* g = cairo_pattern_create_radial(cx - 1.2, cy - 1.4, 0.5, cx, cy, 4.2);
    if (lit) {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.90, 0.96, 1.0);
        cairo_pattern_add_color_stop_rgb(g, 0.4, 0.25, 0.52, 1.0);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.05, 0.16, 0.62);
    } else {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.34, 0.42, 0.52);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.10, 0.14, 0.22);
    }
    cairo_arc(cr, cx, cy, 4.2, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
}

// The model name: baked "UNFAZED" wordmark on a cream band, plus a small
// descriptor and the maker line.
inline void logo(cairo_t* cr)
{
    // cream band, slightly rotated so it reads as part of the paint job
    cairo_save(cr);
    cairo_translate(cr, W / 2, 344.0);
    rounded_rect(cr, -W / 2 + 6, -56.0, W - 12, 112.0, 4, 4, 4, 4);
    cairo_pattern_t* g = cairo_pattern_create_linear(0, -56, 0, 56);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.965, 0.947, 0.894);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.878, 0.851, 0.784);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.35);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_restore(cr);

    set(cr, kBlack);
    uf_brand::draw(cr, W / 2, 348.0, 62.0);
    spaced(cr, "FOUR-STAGE PHASER", W / 2, 372.0, 12.0, 1.5, kBlack);
    set(cr, kOrangeDark);
    uf_maker::draw(cr, W / 2, 394.0, 14.0);
}

// ---- layers ----------------------------------------------------------
enum Layer {
    kLayerBody     = 1 << 0,   // enclosure, panel, print, tread, footswitch
    kLayerKnobs    = 1 << 1,   // SPEED / DEPTH
    kLayerSwitch   = 1 << 2,   // REGEN 3-position
    kLayerLed      = 1 << 3,
    kLayerAll      = 0xff
};

inline double norm(const State& s, int p)
{
    for (const Control& c : kControls)
        if (c.param == p)
            return (s.value[p] - c.min) / (c.max - c.min);
    return 0.0;
}

inline void draw(cairo_t* cr, const State& s, unsigned layers = kLayerAll)
{
    if (layers & kLayerBody) {
        // enclosure
        cairo_new_path(cr);
        cairo_pattern_t* g = body_gradient();
        rounded_rect(cr, 1, 1, W - 2, H - 2, 11, 11, 11, 11);
        cairo_set_source(cr, g);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(g);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);

        stripes(cr);

        rounded_rect(cr, 3, 3, W - 6, H - 6, 9, 9, 9, 9);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.30);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);

        // black control panel
        cairo_new_path(cr);
        rounded_rect(cr, 14, 12, W - 28, 268, 6, 6, 6, 6);
        cairo_pattern_t* pg = panel_gradient();
        cairo_set_source(cr, pg);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(pg);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
        cairo_set_line_width(cr, 1.1);
        cairo_stroke(cr);
        rounded_rect(cr, 16, 14, W - 32, 264, 5, 5, 5, 5);
        cairo_set_source_rgba(cr, 1, 1, 1, 0.10);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);

        // status lamp legend
        spaced(cr, "ON", W / 2, 30.0, 9.0, 1.4, kInk);

        // knob legends and scales
        const char* names[2] = { "SPEED", "DEPTH" };
        for (int i = 0; i < 2; ++i) {
            text(cr, names[i], KX[i], 100.0, 12.5, kInk, kCenter, true,
                 "DejaVu Sans", 0.0, 52.0);
            text(cr, i == 0 ? "SLOW" : "MIN", KX[i] - 24, 182.0, 7.0, kSoft, kRight, false, "DejaVu Sans");
            text(cr, i == 0 ? "FAST" : "MAX", KX[i] + 24, 182.0, 7.0, kSoft, kLeft, false, "DejaVu Sans");
        }

        // REGEN selector
        text(cr, "REGEN", SW_X, SW_Y - 17.0, 10.5, kInk, kCenter, true,
             "DejaVu Sans", 0.0, 45.0);
        text(cr, "SCRIPT", SW_X - 42, SW_Y + 22.0, 7.5, kSoft, kCenter, false, "DejaVu Sans");
        text(cr, "BLOCK",  SW_X,      SW_Y + 22.0, 7.5, kSoft, kCenter, false, "DejaVu Sans");
        text(cr, "MORE",   SW_X + 42, SW_Y + 22.0, 7.5, kSoft, kCenter, false, "DejaVu Sans");

        // body print: in/out and the model name
        text(cr, "OUTPUT", 30, 272, 9.5, kSoft, kLeft, true, "DejaVu Sans", 0.0, 50.0);
        text(cr, "INPUT", W - 30, 272, 9.5, kSoft, kRight, true, "DejaVu Sans", 0.0, 44.0);
        cairo_set_source_rgba(cr, 0.70, 0.68, 0.64, 0.9);
        cairo_set_line_width(cr, 1.1);
        cairo_move_to(cr, 20, 269); cairo_line_to(cr, 28, 269);
        cairo_move_to(cr, W - 28, 269); cairo_line_to(cr, W - 20, 269);
        cairo_stroke(cr);
        cairo_move_to(cr, 22, 266.5); cairo_line_to(cr, 19, 269); cairo_line_to(cr, 22, 271.5);
        cairo_move_to(cr, W - 22, 266.5); cairo_line_to(cr, W - 19, 269); cairo_line_to(cr, W - 22, 271.5);
        cairo_stroke(cr);

        logo(cr);

        tread(cr, s.value[P_BYPASS] > 0.5f);
        screw(cr, W / 2, H - 11, 4.6, true);
    }

    if (layers & kLayerKnobs)
        for (int i = 0; i < 2; ++i)
            cream_knob(cr, KX[i], KNOB_Y, KNOB_R, norm(s, P_SPEED + i));

    if (layers & kLayerSwitch)
        slide_switch(cr, SW_X, SW_Y, int(s.value[P_REGEN] + 0.5f), 3);

    if (layers & kLayerLed)
        led(cr, LED_X, LED_Y, s.value[P_BYPASS] < 0.5f);
}

} // namespace uf_art
