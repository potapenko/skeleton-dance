#pragma once
#include "camera.hpp"

namespace procession {
// Continuous texture on the roll. The small strokes follow the long axis
// of the meadow. Only the ground receives this glaze, behind every object.
class Pigment {
    Sheet wash{1973,274};
    static double dot(int x,int y,int period){
        x=(x%period+period)%period;
        uint32_t k=uint32_t(x)*0xcaf7bb9dU+uint32_t(y)*0x19660dU+5893;
        k=(k^(k>>13))*0x27d4eb2dU;
        return double(k^(k>>15))/4294967296.-.5;
    }
    static double flow(double x,double y,int cells) {
        x=x*cells/1973.;
        int i=int(std::floor(x)),j=int(std::floor(y));
        double u=ease(x-i),v=ease(y-j);
        return lerp(lerp(dot(i,j,cells),dot(i+1,j,cells),u),
                    lerp(dot(i,j+1,cells),dot(i+1,j+1,cells),u),v);
    }
public:
    Pigment(){
        auto bytes=wash.data();
        int step=cairo_image_surface_get_stride(wash.surface);
        for(int y=0;y<wash.height;++y){
            auto row=reinterpret_cast<uint32_t*>(bytes+y*step);
            double fade=range(y,5,67)*(1.-.39*range(y,179,271));
            for(int x=0;x<wash.width;++x){
                double z=y+4.*flow(x,y/32.,58);
                double pigment=22.*flow(x,z/9.,96)+16.*flow(x,z/3.8,353);
                double grain=18.*flow(x,z/3.2,1445)+14.*dot(x,y,1973);
                double t=(grain+pigment)*fade;
                uint32_t alpha=uint32_t(std::abs(t)*1.71);
                row[x]=(alpha<<24)|(t>0 ? ((alpha*9/10)<<16 | (alpha<<8) | alpha)
                                         : ((alpha/6)<<16 | (alpha/6)<<8 | (alpha/3)));
            }
        }
        cairo_surface_mark_dirty(wash.surface);
    }
    void paint(cairo_t* c)const{
        Layer keep(c);
        cairo_set_source_surface(c,wash.surface,0,104);
        cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BILINEAR);
        cairo_pattern_set_extend(cairo_get_source(c),CAIRO_EXTEND_REPEAT);
        cairo_rectangle(c,0,104,1973,274);cairo_fill(c);
    }
};
} // namespace procession
