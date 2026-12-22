#pragma once
#include "performance.hpp"

namespace ribs {
// Shade the live Cairo vector paths. Only their white interiors carry the
// surface relief. Keep the underlying ink and all uncovered holes unchanged.
struct Enamel {
    struct Tint { double r,g,b; };
    static Tint blendTone(Tint a, Tint b, double t) {
        return {lerp(a.r,b.r,t),lerp(a.g,b.g,t),lerp(a.b,b.b,t)};
    }
    static uint32_t channelAt(uint32_t pixel, int bit, double tone,
                              double edge, int coverage) {
        int alpha=int(pixel>>24), base=int((pixel>>bit)&255);
        double delta=std::min(0.,tone+edge-255.)*coverage/255.;
        int result=std::clamp(int(std::lround(base+delta)),0,alpha);
        return uint32_t(result)<<bit;
    }

    static void light(Sheet& cel, Point skull, bool lower, double dim) {
        auto pixels=reinterpret_cast<uint32_t*>(cel.data());
        int stride=cairo_image_surface_get_stride(cel.surface)/4;
        const double scale=cel.height/360.;
        // Integrate a single continuous edge falloff. Two samples at
        // fixed distances left two visible rings along the cheek.
        const int v=std::max(1,int(std::ceil(scale*2.05)));
        std::vector<double> weight(v+1);
        double total=0.;
        for (int k=1;k<=v;++k) {
            weight[k]=1.-std::pow((k-.5)/v,2);
            total+=weight[k];
        }
        for (double& w:weight) w*=15./(255.*total);
        const Tint warm=lower ? Tint{227,208,170} : Tint{250,232,196};
        const Tint top=lower ? Tint{254,239,208} : Tint{255,249,221};
        const Tint shade=lower ? Tint{197,182,166} : Tint{221,201,159};
        // Read bone coverage from the blue channel before illumination.
        // Freeze the coverage plane as the tint changes under the brush.
        const int x0=int((lower?202:46)*scale), x1=cel.width;
        const int y0=std::max(v,int((lower?156:4)*scale));
        const int y1=int((lower?338:318)*scale);
        std::vector<unsigned char> surface(stride*cel.height);
        for (int j=y0;j<y1;++j)
            for (int i=x0; i<x1;++i) {
                uint32_t value=pixels[j*stride+i];
                int alpha=int(value>>24);
                surface[j*stride+i]=static_cast<unsigned char>(
                    std::clamp((int(value&255)*255-alpha*32+111)/223,0,255));
            }
        for (int j=y0;j<y1;++j) {
            const double y=(j+.5)/scale;
            for (int i=x0; i<x1;++i) {
                auto& value=pixels[j*stride+i];
                int alpha=int(value>>24);
                if (alpha<10 || (value&255)<35) continue;
                int coverage=surface[j*stride+i];
                if (coverage<1) continue;
                double x=(i+.5)/scale;
                auto relief=[&](int d) {
                    auto bank=[&](int offset) {
                        return int(surface[j*stride+i+offset]);
                    };
                    return bank(d*stride)+bank(d)-bank(-d*stride)-bank(-d);
                };
                double edge=0.;
                if (i>=v && i+v<x1) {
                    for (int k=1;k<=v;++k) edge+=weight[k]*relief(k);
                }
                double a=(x-skull.x+12)/57., b=(y-skull.y+14)/73.;
                double radial=std::min(1.,a*a+b*b);
                double face=1.-range(std::hypot(x-skull.x,y-skull.y),37,71);
                Tint body=blendTone(warm,shade,.34*range(y,160,320));
                Tint enamel=blendTone(top,shade,radial);
                Tint tone=blendTone(body,enamel,face);
                if (dim<1. && !lower && x>222 && y<186)
                    tone=blendTone(tone,Tint{186,168,143},(1-dim)*range(x,222,314));
                value = (value&0xff000000) | channelAt(value,16,tone.r,edge,coverage)
                      | channelAt(value,8,tone.g,edge,coverage)
                      | channelAt(value,0,tone.b,edge,coverage);
            }
        }
        cairo_surface_mark_dirty(cel.surface);
    }
};
} // namespace ribs
