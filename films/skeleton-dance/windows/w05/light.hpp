#pragma once
#include "../../../../engine/scene.hpp"

namespace midnight {
using namespace playphraseme;

// Work in the same display colour space as the palette. Round only once,
// after the light, penumbra and reflected colour on this plane are combined.
struct Pigment {
    double r,g,b;
    Pigment(Color c):r((c>>16)&255),g((c>>8)&255),b(c&255){}
    Pigment(double red,double green,double blue):r(red),g(green),b(blue){}
    Pigment toward(Pigment other,double t)const{
        return {r+(other.r-r)*t,g+(other.g-g)*t,b+(other.b-b)*t};
    }
    Pigment value(double d)const{return {r+d,g+d,b+d};}
    Color rounded(double d)const{
        auto level=[d](double v){return Color(std::clamp(v+d+.5,0.,255.));};
        return 0xff000000u|(level(r)<<16)|(level(g)<<8)|level(b);
    }
};

// Each neighbouring pair shares equal and opposite rounding bias. The
// positions belong to the fixed set. No random change on held exposures.
inline double pairOffset(unsigned x,unsigned y,unsigned size){
    unsigned a=x/size,b=y/size;
    unsigned v=(a>>1)*0x85ebca6bu + b*0x9e3779b9u + size*0xc2b2ae35u;
    v=(v^(v>>16))*0x7feb352du;
    v=(v^(v>>15))*0x846ca68bu;
    v^=v>>16;
    return ((v>>8)*(1./8388608.)-1.)*((a&1)?-1.:1.);
}

// The path remains available to the inker. Only the area under the path
// receives this field, including when a different view hides the actors.
template<class F> void paintSurface(cairo_t* c,F light,double scatter=1.){
    Layer keep(c);
    cairo_clip_preserve(c);
    cairo_matrix_t map;
    cairo_get_matrix(c,&map);
    if(cairo_matrix_invert(&map)!=CAIRO_STATUS_SUCCESS)
        throw std::runtime_error("Invalid camera transform");
    cairo_identity_matrix(c);
    double l,t,r,b;
    cairo_clip_extents(c,&l,&t,&r,&b);
    int x0=int(std::floor(l)),y0=int(std::floor(t));
    int w=int(std::ceil(r))-x0,h=int(std::ceil(b))-y0;
    if(w<1||h<1)return;
    Sheet swatch(w,h);
    auto bytes=swatch.data();
    const int stride=cairo_image_surface_get_stride(swatch.surface);
    for(int j=0;j<h;++j){
        auto row=reinterpret_cast<Color*>(bytes+stride*j);
        const unsigned v=y0+j;
        double x=x0+.5,y=v+.5;
        cairo_matrix_transform_point(&map,&x,&y);
        for(int i=0;i<w;++i){
            const unsigned u=x0+i;
            const double bias=.52*pairOffset(u,v,1)+.61*pairOffset(v,u,2)+.48*pairOffset(u,v,4);
            row[i]=light(x+i*map.xx,y+i*map.yx).rounded(scatter*bias);
        }
    }
    cairo_surface_mark_dirty(swatch.surface);
    cairo_set_source_surface(c,swatch.surface,x0,y0);
    cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_NEAREST);
    cairo_paint(c);
}
} // namespace midnight
