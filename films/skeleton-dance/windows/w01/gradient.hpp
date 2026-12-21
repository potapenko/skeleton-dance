#pragma once
#include "../../../../engine/scene.hpp"

namespace overture::light {
using playphraseme::Color;
using playphraseme::Sheet;
using playphraseme::Layer;
using playphraseme::lerp;

struct Tone {
    double r,g,b;
};

inline Tone rgb(Color ink) {
    return {double(ink>>16), double(ink>>8&255), double(ink&255)};
}

inline Tone tint(Tone a,Tone b,double t) {
    return {lerp(a.r,b.r,t),lerp(a.g,b.g,t),lerp(a.b,b.b,t)};
}

// Keep the long ramp almost linear, with a horizontal tangent as it
// meets the other side of a highlight.
inline double shoulder(double t) {
    return t+t*t*t*t*t*t*t*(1-t);
}

inline Tone pool(Tone base,Tone light,double dx,double dy,double amount) {
    double q=std::max(0.,1.-dx*dx-dy*dy);
    return tint(base,light,amount*q*q*q);
}

inline Tone card(double x,double y) {
    const double t=(y-12.)/335.;
    const auto top=rgb(0x110d27),violet=rgb(0x241a41);
    const auto blue=rgb(0x141d3b),bottom=rgb(0x0b0d22);
    Tone base=t<.29?tint(top,violet,shoulder(t/.29)):
              t<.64?tint(violet,blue,playphraseme::ease((t-.29)/.35)):
                    tint(bottom,blue,shoulder((1.-t)/.36));
    base=pool(base,rgb(0x735384),(x-227)/248,(y-126)/173,.135);
    return pool(base,rgb(0x436386),(x-255)/222,(y-243)/119,.11);
}

struct Sky {
    Tone top,centre,bottom;
    double start,span,peak,returnLight;

    static Sky at(int level,bool late) {
        if(level>=175) {
            const double f=level/220.;
            return {tint(rgb(0x07081b),rgb(0x242853),f),
                    tint(rgb(0x0a0b1e),rgb(0x313966),f),
                    tint(rgb(0x060713),rgb(0x1f214a),f),
                    -36.,458.,.41,late?.079:0.};
        }
        const double f=level/36.;
        return {tint(rgb(0x030409),rgb(0x11142c),f),
                tint(rgb(0x06081a),rgb(0x1d2543),f),
                tint(rgb(0x030611),rgb(0x171a37),f),
                -3.,379.,.48,late?.10:0.};
    }

    Tone operator()(double x,double y) const {
        const double t=(y-start)/span;
        const Tone base=t<peak?tint(top,centre,shoulder(t/peak)):
                               tint(bottom,centre,shoulder((1.-t)/(1.-peak)));
        if(!returnLight) return base;
        return pool(base,rgb(0x7387ae),(x-509)/174,(y-161)/263,returnLight);
    }
};

// Put one sample in each quarter of the rounding interval per 2 by 2
// cell. Shuffle the order spatially, never in time. The three scales
// keep low-amplitude colour differences through chroma subsampling and
// inter-frame compression. The largest cell is four delivery pixels.
inline Tone thresholds(unsigned x,unsigned y,unsigned seed) {
    unsigned s=(x/2)*0x5c5fa9a1U+(y/2)*0x84ca8f1dU+seed;
    s^=s>>16; s*=0x7feb352dU;
    s^=s>>15; s*=0x846ca68bU;
    s^=s>>16;
    const unsigned phase=(x&1U)|((y&1U)<<1);
    auto offset=[phase](unsigned bits) {
        const unsigned rank=phase^(bits&3U);
        return (rank+((bits>>2)&255U)/256.)*.25-.5;
    };
    return {offset(s),offset(s>>10),offset(s>>20)};
}

inline Tone dither(unsigned x,unsigned y) {
    const auto block=thresholds(x/4,y/4,12);
    const auto chroma=thresholds(x/2,y/2,332);
    const auto fine=thresholds(x,y,263);
    return {2.02*block.r+.56*chroma.r+.6*fine.r,
            2.02*block.g+.56*chroma.g+.6*fine.g,
            2.02*block.b+.56*chroma.b+.6*fine.b};
}

// Quantise at the intended optical density. Cairo applies the same
// gain later to the complete card, including the unmodified lettering.
inline Color sample(Tone t,Tone offset,double gain) {
    auto channel=[&](double c,double d) {
        const double result=std::floor(c*gain+d+.5)/gain;
        return Color(std::clamp(result+.5,0.,255.));
    };
    return 0xff000000U|(channel(t.r,offset.r)<<16)|
           (channel(t.g,offset.g)<<8)|channel(t.b,offset.b);
}

template<class Field>
void paint(cairo_t* ctx,double gain,Field field) {
    // A strip is enough. Keep the camera clip on the destination and
    // never read back or filter any part of the existing drawing.
    auto* target=cairo_get_target(ctx);
    const int w=cairo_image_surface_get_width(target);
    const int h=cairo_image_surface_get_height(target);
    constexpr int rows=48;
    Sheet strip(w,rows);
    const auto stride=cairo_image_surface_get_stride(strip.surface);
    Layer local(ctx);
    cairo_identity_matrix(ctx);
    const double spacing=360./h;
    for(int y0=0;y0<h;y0+=rows) {
        auto* pixels=strip.data();
        int stop=std::min(h,y0+rows);
        for(int y=y0;y<stop;++y) {
            auto* row=reinterpret_cast<Color*>(pixels+(y-y0)*stride);
            for(int x=0;x<w;++x) {
                Tone value=field((x+.5)*spacing,(y+.5)*spacing);
                row[x]=sample(value,dither(x,y),gain);
            }
        }
        cairo_surface_mark_dirty(strip.surface);
        cairo_set_source_surface(ctx,strip.surface,0,y0);
        cairo_rectangle(ctx,0,y0,w,stop-y0);
        cairo_fill(ctx);
    }
}
} // namespace overture::light
