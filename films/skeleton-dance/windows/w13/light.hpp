#pragma once
#include "survey.hpp"

namespace call_and_hide {
// Evaluate smooth fields once in floating point. Stratified rounding is
// fixed in print coordinates, including on a cold start inside a hold.
struct Light {
    struct RGB {
        double r,g,b;
        RGB(double red,double green,double blue):r(red),g(green),b(blue){}
        RGB(Color col):r((col>>16)&255),g((col>>8)&255),b(col&255){}
        RGB to(RGB end,double u) const {
            u=unit(u);
            return {lerp(r,end.r,u),lerp(g,end.g,u),lerp(b,end.b,u)};
        }
        RGB shift(double d) const {return {r+d,g+d,b+d};}
    };
    static double grain(unsigned i,unsigned j,unsigned salt) {
        unsigned h=((i>>1)*0x7feb352du)^((j>>1)*0x9e3779b9u)^salt;
        h=(h^(h>>16))*0x85ebca6bu;
        h=(h^(h>>13))*0xc2b2ae35u;
        h^=h>>16;
        unsigned quadrant=(i&1)|((j&1)<<1);
        return ((quadrant^(h&3))*256.+((h>>2)&255)+.5)/1024.-.5;
    }
    static Color sample(RGB c,int x,int y,double strength) {
        double d=strength*(1.85*grain(x/4,y/4,37)+.85*grain(x/2,y/2,149)+.55*grain(x,y,737))+.5;
        auto round=[&](double v){return Color(std::clamp(v+d,0.,255.));};
        return 0xff000000u|(round(c.r)<<16)|(round(c.g)<<8)|round(c.b);
    }
    template<class F> static void field(Sheet& sheet,F shade,double strength) {
        double scale=360./sheet.height;
        auto* p=reinterpret_cast<Color*>(sheet.data());
        for(int j=0;j<sheet.height;++j) {
            double y=(j+.5)*scale;
            for(int i=0;i<sheet.width;++i)
                *p++=sample(shade((i+.5)*scale,y),i,j,strength);
        }
        cairo_surface_mark_dirty(sheet.surface);
    }
    static double square(double u){return u*u;}
    static RGB moon(double x,double y) {
        double r=std::sqrt(square((x-244.8)/123.15)+square((y-205.6)/125.65));
        RGB outside=RGB(0x392850).to(0x805b8b,range(y,-24,187)).to(0x232448,range(y,190,380));
        outside=outside.to(0xe28b99,.51*range(r,1.96,.98)).to(0xffc483,.48*range(r,1.33,.98));
        if(r>1.002)return outside;
        RGB disc=RGB(0xfffee6).to(0xffebb3,range(r,0,.85)).to(0xffc87f,.86*range(r,.74,1.02));
        return outside.to(disc,range(r,1.001,.999));
    }
    static RGB dusk(double x,double y) {
        double v=range(y,-30,137);
        RGB sky=RGB(0x281d4a).to(0x795888,v);
        return sky.to(0xf1a68f,.6*v*bell(x,190,164));
    }
    // One clipped wash for the entire bird. No seams between the
    // brow, flanks and belly, or light over a true opening.
    static void plumage(cairo_t* c,double top,double lean) {
        cairo_push_group_with_content(c,CAIRO_CONTENT_COLOR);
        auto* surface=cairo_get_group_target(c);
        cairo_surface_flush(surface);
        double ox,oy;
        cairo_surface_get_device_offset(surface,&ox,&oy);
        double sx=1,sy=1;
        cairo_user_to_device_distance(c,&sx,&sy);
        auto* pixels=cairo_image_surface_get_data(surface);
        int stride=cairo_image_surface_get_stride(surface);
        for(int j=0;j<cairo_image_surface_get_height(surface);++j){
            auto* row=reinterpret_cast<Color*>(pixels+j*stride);
            double y=(j-oy+.5)/sy;
            for(int i=0;i<cairo_image_surface_get_width(surface);++i) {
                double x=(i-ox+.5)/sx;
                double h=(y-top+.32*(x-224-lean))/(296-top);
                RGB shade=RGB(0x2c2042).to(0x171532,range(h,-.06,.62)).to(0x09091f,range(h,.53,1));
                row[i]=sample(shade,int(i-ox),int(j-oy),1.);
            }
        }
        cairo_surface_mark_dirty(surface);
        cairo_pop_group_to_source(c);
        cairo_paint(c);
    }
};
} // namespace call_and_hide

