#pragma once
#include "../../../../engine/scene.hpp"

namespace landing {
using namespace playphraseme;

// Grass exposed under the lifted crown. Follow the shadow of each
// short stroke and its adjacent reflected light in coordinates of the
// 1973-unit roll. The darker fork travels from right to left twice.
// It belongs behind both figures even when a fingertip crosses it.
struct Apron: Brush {
    using Brush::Brush;
    void blade(Point a,Point u,Point v,Point b,double breadth,Color colour,double strength) {
        band(a,u,v,b,.11*breadth,.81*breadth,.98*breadth,.12*breadth,12);
        Gradient value(a.x,a.y,b.x,b.y);
        value.at(0,colour,.04*strength);
        value.at(.33,colour,.78*strength);
        value.at(.66,colour,strength);
        value.at(1,colour,.05*strength);
        fill(value);
    }
    void expose(Point camera) {
        const double left=camera.x-1973*std::floor(camera.x/1973);
        if(left>616||left+488<478)return;
        Layer save(c);
        shift(-left,camera.y);
        constexpr Color cool=0x0d1029, dew=0x91adbb;
        blade({484,319},{487,318},{490,322},{481,324},2.8,cool,.34);
        blade({497,297},{495,301},{493,302},{494,307},1.8,cool,.34);
        blade({507,305},{506,308},{509,315},{510,320},1.9,cool,.40);
        blade({508,321},{507,324},{510,326},{506,334},2.0,cool,.41);
        blade({516,316},{515,322},{516,328},{515,333},2.9,dew,.18);
        blade({524,302},{524,306},{526,310},{526,316},1.9,cool,.38);
        blade({525,321},{527,323},{524,328},{526,334},2.4,cool,.41);
        blade({532,313},{534,319},{531,320},{530,333},2.3,cool,.48);
        blade({541,318},{540,323},{541,326},{542,330},2.4,dew,.26);
        blade({562,320},{563,325},{560,329},{563,337},2.6,dew,.19);
        blade({579,308},{578,314},{585,318},{580,332},2.6,cool,.43);
        blade({586,308},{586,314},{591,322},{590,335},3.2,dew,.33);
        blade({593,306},{587,313},{596,317},{594,330},3.2,cool,.90);
        blade({596,312},{596,316},{598,321},{599,326},2.7,dew,.44);
        blade({604,318},{603,322},{606,326},{604,329},2.4,cool,.58);
        blade({598,326},{600,331},{597,332},{599,340},2.8,cool,.66);
        blade({603,325},{602,329},{605,333},{604,337},2.8,dew,.36);
        blade({613,310},{610,314},{610,317},{612,322},3.2,dew,.17);
    }
};
} // namespace landing
