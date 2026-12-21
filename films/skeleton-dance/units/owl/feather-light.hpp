#pragma once
#include "clock.hpp"
#include "../../../../engine/scene.hpp"

namespace owl::featherLight {
// Adapt the title wash to the bird's dark, oblique light. Each 2 x 2
// group covers four parts of the rounding interval. Keep its phase in
// print coordinates, independent of the moving clip and the frame clock.
struct Jitter { float r,g,b; };
inline Jitter offsets(unsigned x,unsigned y,unsigned seed){
    unsigned s=(x/2)*0x5c5fa9a1U+(y/2)*0x84ca8f1dU+seed;
    s^=s>>16; s*=0x7feb352dU;
    s^=s>>15; s*=0x846ca68bU;
    s^=s>>16;
    const unsigned phase=(x&1U)|((y&1U)<<1);
    auto value=[phase](unsigned bits){
        return ((phase^(bits&3U))+(((bits>>2)&255U)+.5f)/256.f)*.25f-.5f;
    };
    return {value(s),value(s>>10),value(s>>20)};
}

// This is the pigment inside the original feather mask. Keep the four
// light stops in double precision and round once, before the rim and face.
inline void expose(cairo_t* c,Gradient& field,double strength){
    struct Stop {double at,r,g,b;};
    std::array<Stop,4> stops;
    double x0,y0,x1,y1;
    if(cairo_pattern_get_linear_points(field.p,&x0,&y0,&x1,&y1)!=CAIRO_STATUS_SUCCESS)
        throw std::runtime_error("Expected linear plumage light");
    for(int i=0;i<4;++i){
        auto& q=stops[i];
        double alpha;
        if(cairo_pattern_get_color_stop_rgba(field.p,i,&q.at,&q.r,&q.g,&q.b,&alpha)!=CAIRO_STATUS_SUCCESS
           ||alpha!=1. || (i && q.at<=stops[i-1].at))
            throw std::runtime_error("Expected ordered opaque plumage light stops");
        q.r*=255.;q.g*=255.;q.b*=255.;
    }
    cairo_user_to_device(c,&x0,&y0);cairo_user_to_device(c,&x1,&y1);
    const double dx=x1-x0,dy=y1-y0,m=1./(dx*dx+dy*dy);
    cairo_push_group_with_content(c,CAIRO_CONTENT_COLOR);
    auto* surface=cairo_get_group_target(c);
    if(cairo_surface_get_type(surface)!=CAIRO_SURFACE_TYPE_IMAGE ||
       cairo_image_surface_get_format(surface)!=CAIRO_FORMAT_RGB24){
        cairo_pattern_destroy(cairo_pop_group(c));
        throw std::runtime_error("Expected an RGB plumage group");
    }
    const int w=cairo_image_surface_get_width(surface),h=cairo_image_surface_get_height(surface);
    const int stride=cairo_image_surface_get_stride(surface);
    double ox,oy;
    cairo_surface_get_device_offset(surface,&ox,&oy);
    cairo_surface_flush(surface);
    auto* data=cairo_image_surface_get_data(surface);
    for(int j=0;j<h;++j){
        auto* row=reinterpret_cast<Color*>(data+j*stride);
        unsigned y=unsigned(j-oy);
        const double v=((y+.5-y0)*dy+(.5-x0)*dx)*m;
        for(int i=0;i<w;++i){
            unsigned x=unsigned(i-ox);
            double t=unit(v+x*dx*m);
            int k=t<stops[1].at?0:t<stops[2].at?1:2;
            const auto& a=stops[k];const auto& b=stops[k+1];
            double u=(t-a.at)/(b.at-a.at);
            // Fine variation alone disappears in the 4:2:0 conversion.
            // Keep the larger cells faint enough to avoid visible grain.
            auto coarse=offsets(x/4,y/4,12),pair=offsets(x/2,y/2,332),pixel=offsets(x,y,263);
            auto channel=[&](double first,double last,float block,float half,float fine){
                double delta=(1.62*block+.50*half+.54*fine)*strength;
                return Color(std::clamp(lerp(first,last,u)+.5+delta,0.,255.));
            };
            row[i]=0xff000000U|(channel(a.r,b.r,coarse.r,pair.r,pixel.r)<<16)
                |(channel(a.g,b.g,coarse.g,pair.g,pixel.g)<<8)
                |channel(a.b,b.b,coarse.b,pair.b,pixel.b);
        }
    }
    cairo_surface_mark_dirty(surface);
    cairo_pattern_destroy(field.p);
    field.p=cairo_pop_group(c);
}
} // namespace owl::featherLight
