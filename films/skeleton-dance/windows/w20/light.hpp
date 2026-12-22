#pragma once
#include "motion.hpp"

namespace balance {

// Down and right of the light the same surface turns into half tone.
// Sample the coverage of the newly painted vector enamel only. None of
// these values are film samples. Ink, holes and scenery are left alone.
class Enamel {
    cairo_surface_t* surface = nullptr;
    int width = 0, height = 0;

    static double pool(Point v, double radius) {
        double x = std::max(0., 1. - dot(v,v)/(radius*radius));
        return x*x;
    }

    static double roundoff(unsigned x, unsigned y) {
        unsigned z = x*0x761c395du ^ y*0x4cced827u;
        z = (z^(z>>16))*0x7feb352du;
        z = (z^(z>>15))*0x846ca68bu;
        return (z>>16)/65536. - .5;
    }

public:
    Enamel() = default;
    Enamel(const Enamel&) = delete;
    ~Enamel(){ if (surface) cairo_surface_destroy(surface); }

    void light(cairo_t* c, const std::array<Pins,2>& pins) {
        auto target = cairo_get_target(c);
        int w = cairo_image_surface_get_width(target), h = cairo_image_surface_get_height(target);
        if (!surface || w != width || h != height) {
            if (surface) cairo_surface_destroy(surface);
            surface = cairo_image_surface_create(CAIRO_FORMAT_A8, w, h);
            width = w;
            height = h;
        }
        double left, top, right, bottom;
        cairo_path_extents(c, &left, &top, &right, &bottom);
        double u = h/360.;
        int x0 = std::max(0, int(left*u)-2), x1 = std::min(w, int(right*u)+2);
        int y0 = std::max(0, int(top*u)-2), y1 = std::min(h, int(bottom*u)+2);
        auto mask = cairo_create(surface);
        cairo_set_operator(mask, CAIRO_OPERATOR_CLEAR);
        cairo_paint(mask);
        cairo_set_operator(mask, CAIRO_OPERATOR_OVER);
        cairo_scale(mask,u,u);
        cairo_path_t* paths = cairo_copy_path(c);
        cairo_append_path(mask, paths);
        cairo_path_destroy(paths);
        cairo_set_fill_rule(mask, CAIRO_FILL_RULE_WINDING);
        cairo_set_source_rgba(mask,1,1,1,1);
        cairo_fill(mask);
        auto status = cairo_status(mask);
        cairo_destroy(mask);
        cairo_new_path(c);
        if (status != CAIRO_STATUS_SUCCESS) throw std::runtime_error("Cannot project enamel");

        cairo_surface_flush(surface);
        cairo_surface_flush(target);
        auto pixels = cairo_image_surface_get_data(target);
        auto coverage = cairo_image_surface_get_data(surface);
        int pitch = cairo_image_surface_get_stride(target);
        int stride = cairo_image_surface_get_stride(surface);
        auto sample = [&](int x, int y) -> double {
            return coverage[std::clamp(y,0,h-1)*stride + std::clamp(x,0,w-1)]/255.;
        };
        int radius = std::max(2, int(std::round(2.*u)));
        std::vector<double> weights(radius+1);
        double total = 0.;
        for (int i=1; i<=radius; ++i) {
            weights[i] = std::sin(pi*i/(radius+1.));
            total += weights[i];
        }
        for (int y=y0; y<y1; ++y) {
            for (int x=x0; x<x1; ++x) {
                auto a = coverage[y*stride+x];
                if (!a) continue;
                auto pixel = pixels+y*pitch+4*x;
                Point p = {(x+.5)/u,(y+.5)/u};
                double sky = 0., glow = 0.;
                for (const auto& actor : pins) {
                    sky += pool(p-actor[0]+Point{6,8}, 31);
                    glow += pool(p-actor[2]+Point{8,11}, 47);
                }
                // Integrate the incident light over a penumbra, so the
                // highlight has no contour at a fixed distance from ink.
                double roll = 0.;
                for (int i=1; i<=radius; ++i) {
                    roll += weights[i]*(.38*(sample(x+i,y)-sample(x-i,y))
                                        +.62*(sample(x,y+i)-sample(x,y-i)));
                }
                roll /= total;
                double f = unit(.65 - .19*p.y/360. + .49*sky + .10*glow + .24*roll);
                double grain = roundoff(x,y);
                for (int k=0; k<3; ++k) {
                    auto tone = [&](Color value){return channel(value,8*k)*255.;};
                    double light = lerp(tone(0xddc99f),tone(0xfff0ce),unit(f/.7));
                    light = lerp(light,tone(0xfff6d2),range(f,.65,1.));
                    pixel[k] = uint8_t(std::clamp(lerp(pixel[k],light,a/255.)+grain+.5,0.,255.));
                }
            }
        }
        cairo_surface_mark_dirty(target);
    }
};
} // namespace balance
