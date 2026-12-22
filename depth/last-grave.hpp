#pragma once
#include "camera.hpp"

// The moving lid and the vertical bevel are exposed edges. Only the
// scalloped contour below the bevel meets soil. The incoming grave
// inherits the same projection while it crosses the edge of the view.
namespace playphraseme::relief {
inline void rimContact(cairo_t* c,double swell,bool front){
    depth::Turf bed(c,false);
    auto anchor=[=](double x,double y){
        // The western end is cropped. On the right the corner follows
        // the rigid end of the stone, not the centre of the flex.
        if(x<=-5.)return Point{x,y};
        if(x>=270.)return Point{x+2.*swell,y+4.*swell};
        return Point{x,y+swell*(4.+4.*bell(x,145,95))};
    };
    constexpr Point feet[]={{-5,342},{17,343},{35,346},{53,348},{102,349},
                             {134,347},{163,347},{177,345},{187,348},{203,349},
                             {225,347},{240,350},{270,350}};
    if(!front){
        bed.haze(anchor(132,348),196,14,0x0a0c23,.68);
        bed.haze(anchor(251,349),49,8,0x110e28,.54);
        bed.haze({269+5*swell,332},19,18,0x16142d,.36);
        return;
    }
    for(size_t i=1;i<std::size(feet);i++){
        auto a=feet[i-1],b=feet[i];
        depth::Foot foot{anchor(a.x,a.y),anchor(b.x,b.y),.78,unsigned(3713+i*179)};
        bed.contact(foot,0x111530,.47);
        bed.fringe(foot,i%3==0?4.3:3.15,0x131932,0x4b556f,.85);
    }
}
} // namespace playphraseme::relief

#if PLAYPHRASEME_WINDOW == 29
#include "../films/skeleton-dance/windows/w29/open-grave.hpp"
namespace runhome {
struct PlantedGrave : OpenGrave {
    using OpenGrave::OpenGrave;
    void base(){
        if(!flat)relief::rimContact(c,0,false);
        OpenGrave::base();
        if(!flat)relief::rimContact(c,0,true);
    }
};
}
#else
#include "../films/skeleton-dance/windows/w30/grave.hpp"
namespace lastbone {
struct PlantedGrave : Grave {
    using Grave::Grave;
    void base(){
        if(!flat)relief::rimContact(c,block.swell,false);
        Grave::base();
        if(!flat)relief::rimContact(c,block.swell,true);
    }
};
}
#endif
