#pragma once
#include "yard.hpp"
#include "../../../../engine/clock.hpp"
#include <memory>
#include <cstring>

namespace percussion {

// A stationary graphite texture inside the painted planes. Its coordinates
// belong to the set. It does not accumulate from frame to frame.
class Paper {
    static double point(int x,int y) {
        uint32_t k=uint32_t(x)*0x9e3779b9U+uint32_t(y)*0x85ebca6bU+0x3cc52e71U;
        k=(k^(k>>16))*0x7feb352dU;
        k=(k^(k>>15))*0x846ca68bU;
        return (double(k^(k>>16))/4294967296.)-.5;
    }
    static double cloud(double x,double y) {
        int a=int(std::floor(x)),b=int(std::floor(y));
        double u=ease(x-a),v=ease(y-b);
        return lerp(lerp(point(a,b),point(a+1,b),u),lerp(point(a,b+1),point(a+1,b+1),u),v);
    }
public:
    static void finish(Sheet& sheet) {
        auto data=sheet.data();
        const int pitch=cairo_image_surface_get_stride(sheet.surface);
        const double step=360./sheet.height;
        for(int j=0;j<sheet.height;++j){
            double y=(j+.5)*step;
            double turf=range(y,106.,186.)*lerp(1.,.37,range(y,198.,302.));
            auto row=reinterpret_cast<uint32_t*>(data+j*pitch);
            for(int i=0;i<sheet.width;++i){
                double x=(i+.5)*step;
                double pigment=8.6*cloud(x/23.,y/14.)+5.2*cloud(x/6.7,y/5.1);
                double pencil=7.4*cloud(x/1.03,y/1.7)+5.4*cloud(x/3.5,y/1.7);
                double adjust=(pigment+pencil*turf)*(.66+.51*turf)+point(i,j)*2.1;
                Color v=row[i],result=0xff000000;
                double weight=lerp(.32,1.,range((v>>8)&255,13.,58.));
                int offset=int(std::lround(adjust*weight));
                for(int bit:{0,8,16})
                    result|=Color(std::clamp(int((v>>bit)&255)+offset,0,255))<<bit;
                row[i]=result;
            }
        }
        cairo_surface_mark_dirty(sheet.surface);
    }
};

class Stage {
    mutable std::unique_ptr<Sheet> background;
    static bool inside(int n){
        return (n>=5389 && n<5893) || (n>=6697 && n<7117);
    }
public:
    void paint(cairo_t* ctx,Cue cue)const{
        if(!inside(cue.drawing))throw std::out_of_range("Outside the two rib performances");
        Layer state(ctx);
        double dx=0.,dy=1.;
        cairo_user_to_device_distance(ctx,&dx,&dy);
        int height=int(std::lround(360*std::hypot(dx,dy)));
        int width=int(std::lround(height*61./45));
        if(height<1||height>4320)throw std::invalid_argument("Unexpected percussion camera");
        if(!background||background->height!=height){
            auto paper=std::make_unique<Sheet>(width,height);
            cairo_scale(paper->ctx,width/488.,height/360.);
            Yard(paper->ctx).draw();
            paper->check();
            Paper::finish(*paper);
            background=std::move(paper);
        }
        cairo_scale(ctx,488./width,360./height);
        cairo_set_source_surface(ctx,background->surface,0,0);
        cairo_pattern_set_extend(cairo_get_source(ctx),CAIRO_EXTEND_PAD);
        cairo_paint(ctx);
    }
};

class Background {
    Stage set;
    Sheet print;
public:
    explicit Background(int height):print(height*61/45,height){
        cairo_scale(print.ctx,height/360.,height/360.);
    }
    Sheet& draw(Cue cue){
        set.paint(print.ctx,cue);
        print.check();
        return print;
    }
};
} // namespace percussion

#if !defined(PLAYPHRASEME_EMBED) && __INCLUDE_LEVEL__ == 1
namespace assignment {using Player=percussion::Background;}
#endif
