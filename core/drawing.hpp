#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cairo.h>

namespace kvakva {

using Color = std::uint32_t;
constexpr Color ink = 0x071635, sea = 0x00c8c1, lime = 0x83d900;
constexpr Color sun = 0xffda0a, cream = 0xfff1be, white = 0xffffff;
constexpr double pi = 3.14159265358979323846;
constexpr double rad = pi / 180.0;
inline double unit(double x) { return std::clamp(x, 0., 1.); }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double ease(double x) { x = unit(x); return x * x * (3 - 2 * x); }
inline double range(double t, double a, double b) { return ease((t - a) / (b - a)); }
inline double window(double t, double a, double b, double c, double d) {
    return range(t, a, b) * (1 - range(t, c, d));
}
inline double bell(double t, double center, double width) {
    double x = (t - center) / width;
    return std::exp(-x * x);
}
inline double channel(Color c, int shift) { return ((c >> shift) & 255) / 255.; }

struct Gradient {
    cairo_pattern_t* p;
    Gradient(double x0, double y0, double x1, double y1)
        : p(cairo_pattern_create_linear(x0, y0, x1, y1)) {}
    Gradient(double x, double y, double r)
        : p(cairo_pattern_create_radial(x, y, 0, x, y, r)) {}
    Gradient(const Gradient&) = delete;
    ~Gradient() { cairo_pattern_destroy(p); }
    void at(double t, Color col, double alpha = 1) {
        cairo_pattern_add_color_stop_rgba(p, t, channel(col, 16), channel(col, 8),
                                          channel(col, 0), alpha);
    }
};

struct Layer {
    cairo_t* c;
    explicit Layer(cairo_t* ctx) : c(ctx) { cairo_save(c); }
    Layer(const Layer&) = delete;
    ~Layer() { cairo_restore(c); }
};

struct Drawing {
    cairo_t* c;
    explicit Drawing(cairo_t* context) : c(context) {
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    }
    void move(double x, double y) { cairo_move_to(c, x, y); }
    void line(double x, double y) { cairo_line_to(c, x, y); }
    void curve(double a, double b, double d, double e, double x, double y) {
        cairo_curve_to(c, a, b, d, e, x, y);
    }
    void close() { cairo_close_path(c); }
    void clip() { cairo_clip(c); }
    void shift(double x, double y) { cairo_translate(c, x, y); }
    void scale(double x, double y) { cairo_scale(c, x, y); }
    void rotate(double deg) { cairo_rotate(c, deg * rad); }
    void color(Color col, double alpha = 1) {
        cairo_set_source_rgba(c, channel(col, 16), channel(col, 8), channel(col, 0), alpha);
    }
    void fill(Color col, double a = 1) { color(col, a); cairo_fill(c); }
    void fill(const Gradient& g) { cairo_set_source(c, g.p); cairo_fill(c); }
    void paint(Color col, double a = 1) { color(col, a); cairo_paint(c); }
    void paint(const Gradient& g) { cairo_set_source(c, g.p); cairo_paint(c); }
    void stroke(double weight, Color col = ink, double a = 1) {
        cairo_set_line_width(c, weight);
        color(col, a);
        cairo_stroke(c);
    }
    void outlined(const Gradient& g, double width) {
        cairo_set_source(c, g.p);
        cairo_fill_preserve(c);
        stroke(width);
    }
    void oval(double x, double y, double rx, double ry, double tilt = 0) {
        if (rx <= 0 || ry <= 0) return;
        Layer local(c);
        shift(x, y);
        rotate(tilt);
        scale(rx, ry);
        cairo_new_sub_path(c);
        cairo_arc(c, 0, 0, 1, 0, 2 * pi);
        close();
    }
    void dot(double x, double y, double r, Color col, double a = 1) {
        oval(x, y, r, r);
        fill(col, a);
    }
    void shine(double x, double y, double r, Color col, double angle = 0, double alpha = 1) {
        if (r < .1) return;
        Layer local(c);
        shift(x, y);
        rotate(angle);
        move(0, -r);
        for (int j = 0; j < 4; ++j) {
            curve(.11*r, -.24*r, .2*r, -.14*r, r, 0);
            rotate(90);
        }
        close();
        fill(col, alpha);
    }
};

} // namespace kvakva
