#pragma once
#include "camera.hpp"

namespace procession {

// The earlier solo barely reaches the upper border of the survey.
// The higher viewpoint reveals a further strip of branches. Extend
// clipped stems and taper the tips, retaining the original roots.
inline void reveal(panorama::Set& set) {
    for(int k: {panorama::Set::Brushwood,panorama::Set::Boughs,
                panorama::Set::Core,panorama::Set::Bark,panorama::Set::Edge}){
        for(size_t j=0;j<set.outlines[k].size();++j){
            auto& path=set.outlines[k][j];
            auto [l,r]=set.extents[k][j];
            double top=360,bottom=-360;
            for(Point p:path){top=std::min(top,p.y);bottom=std::max(bottom,p.y);}
            if(top>-8.)continue;
            bool tip=bottom<25 && r-l<11.;
            // Closed islands wholly inside the survey margin carry no trunk.
            if(tip&&bottom<2.2&&r-l<3.6){
                for(auto& p:path)p.y-=38.;
                continue;
            }
            for(auto& p:path){
                double t=range(-p.y,-2.,10.);
                if(tip){
                    double u=range(bottom-p.y,0.,bottom-top);
                    p.x=lerp(p.x,(l+r)*.5,.92*u)+std::sin(l*.15)*u*2.;
                    p.y+=u*1.8;
                }else p.y-=16.*t;
            }
        }
    }
}

// Upper limbs and roots read across the travelling landscape. Coordinates
// are in the same space as the original landmarks on the long roll.
struct Details : Brush {
    using Brush::Brush;
    void limb(Point a,Point b0,Point b1,Point z,double r,double t=.12,Color pigment=0x1c152f,double opacity=.86){
        band(a,b0,b1,z,r,r*.83,r*.38,t);fill(pigment,opacity);
    }
    void forks(double left) {
        auto seen=[=](double a,double b){return left<b && left+488>a;};
        if(seen(0,101)){
            limb({5,62},{26,48},{29,37},{42,-18},2.25);
            limb({25,39},{44,33},{36,27},{57,25},1.14);
            limb({16,54},{48,51},{39,37},{58,44},1.35);
            limb({37,8},{39,-6},{51,-2},{57,-13},1.18);
            limb({14,61},{7,29},{25,18},{14,1},1.41);
            limb({26,35},{17,21},{31,16},{29,6},.94);
        }
        if(seen(92,434)){
            // The descending bough arches above the first arrivals.
            move(111,31);curve(118,14,136,0,121,-25);line(185,-25);
            curve(184,-6,150,5,155,23);line(119,49);close();fill(0x110c27);
            limb({122,28},{148,-5},{184,1},{212,-1},10.,2.,0x17102c);
            limb({166,2},{208,-4},{225,-2},{240,-17},5.,1.6);
            limb({234,-11},{244,2},{267,-15},{306,1},3.65,1.75);
            limb({267,-4},{311,-9},{341,10},{380,15},2.82);
            limb({279,-5},{300,7},{339,-10},{362,-17},3.05);
            limb({338,6},{355,13},{381,-6},{407,1},2.);
            limb({321,3},{309,18},{298,9},{285,24},1.2);
            limb({214,-1},{220,5},{230,16},{242,8},1.7);
            limb({123,28},{133,6},{158,5},{171,-18},1.5,.28,0x927694,.53);
            for(Point p: {Point{219,10},{232,8},{287,23},{295,19},{313,20},
                          {369,11},{378,15},{390,3},{397,7},{410,-8},{417,-6},{431,-11}}){
                oval(p.x,p.y,4.65,2.2,p.x>345?21.:-28.);fill(0x20142f,.92);
            }
            limb({334,82},{354,34},{337,10},{341,-6},.88);
            limb({330,74},{326,41},{342,33},{331,16},.84);
            limb({327,90},{335,63},{347,64},{356,35},1.14);
            limb({349,52},{352,35},{362,39},{360,10},.89);
        }
        if(seen(529,856)){
            limb({602,92},{585,48},{604,11},{597,-19},5.);
            limb({596,44},{604,28},{623,28},{623,-21},2.);
            limb({605,42},{626,18},{641,21},{647,-13},1.45);
            limb({593,87},{564,59},{578,23},{560,-9},1.36);
            limb({576,52},{561,29},{590,15},{570,-16},.98);
            limb({716,26},{711,-3},{742,12},{748,-23},6.3);
            limb({705,69},{686,38},{702,4},{677,-11},2.12);
            limb({768,73},{750,49},{763,22},{757,2},1.85);
            limb({830,60},{805,38},{825,21},{801,-12},2.24);
            limb({834,67},{848,24},{837,5},{846,-18},4.6);
            limb({825,45},{817,21},{842,30},{832,7},2.);
        }
        if(seen(916,1000)){
            limb({952,96},{941,55},{967,47},{967,-4},1.9);
            limb({953,76},{933,29},{957,16},{947,-13},1.12);
            limb({956,56},{954,29},{971,25},{977,-6},1.14);
            limb({953,58},{938,46},{927,55},{918,23},1.04);
        }
        if(seen(1160,1449)){
            limb({1239,11},{1253,14},{1242,1},{1238,-25},11.,6.);
            limb({1258,54},{1242,11},{1199,41},{1199,-20},3.6,1.5);
            limb({1213,24},{1196,-13},{1184,7},{1174,-5},1.46);
            limb({1400,92},{1372,46},{1386,30},{1371,11},1.4);
            limb({1412,72},{1427,43},{1416,23},{1427,12},1.2);
        }
        if(seen(1610,1750)){
            limb({1686,83},{1697,34},{1687,21},{1690,-16},2.16);
            limb({1669,61},{1663,43},{1674,22},{1669,-8},2.);
            limb({1678,88},{1639,73},{1651,33},{1646,-1},1.58);
            limb({1687,75},{1712,51},{1717,69},{1727,51},1.45);
            limb({1702,49},{1715,17},{1695,15},{1711,-17},1.1);
            limb({1706,48},{1740,35},{1717,22},{1727,-5},1.03);
        }
        if(seen(1855,1973)){
            limb({1967,57},{1961,21},{1974,18},{1964,-21},10.,6.);
            limb({1959,64},{1902,80},{1919,31},{1907,12},2.33);
            limb({1919,54},{1903,24},{1946,20},{1932,5},1.74);
            limb({1958,16},{1935,21},{1948,-8},{1934,-13},1.72);
        }
    }
    void openSky(double left) {
        // The narrow caps of the solo survey above this bough belong to
        // the camera edge. Reopen the measured sky and redraw the bough.
        Gradient light(0,-6.,0,148.);
        light.at(0,0x21183e);light.at(.31,0x412e60);light.at(.61,0x604273);
        light.at(.87,0xa5789d);light.at(1,0x976b96);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(light.p,CAIRO_DITHER_BEST);
#endif
        if(left<506&&left+488>175) {
            move(173,-26);line(508,-26);line(504,13);
            curve(455,5,413,21,379,11);
            curve(331,5,267,10,176,6);close();fill(light);
        }
        if(left<1200&&left+488>977) {
            move(978,-24);line(1191,-24);line(1188,23);
            curve(1101,38,1051,47,980,32);close();fill(light);
        }
    }
    void joinTrunk(double offset){
        Layer here(c);
        shift(offset,0.);
        move(-41,145);curve(-38,121,-21,101,-16,81);
        curve(-15,66,-24,65,-18,51);curve(-19,40,-22,15,-16,-24);
        line(6,-24);curve(-3,17,23,44,9,67);
        curve(2,88,-11,91,-9,113);curve(-7,137,-3,141,16,151);
        curve(-4,149,-7,159,-28,168);curve(-29,161,-44,156,-41,145);close();
        Gradient trunk(-36,119,12,129);
        trunk.at(0,0x281b3e);trunk.at(.32,0x1b1433);trunk.at(.78,0x110d2e);trunk.at(1,0x241935);
        fill(trunk);
        limb({-28,155},{-12,140},{-33,112},{-3,78},2.8,.4,0x835d82,.42);
        limb({-10,102},{-2,78},{12,77},{8,42},2.37,.86,0xa77f9d,.45);
        limb({-31,129},{-51,171},{-35,148},{-72,172},3.7,.3,0x18142e);
        limb({-31,142},{-33,155},{-36,169},{-56,176},3.6);
        limb({-18,129},{-15,159},{16,147},{37,165},3.2,.4);
        limb({-16,133},{-22,164},{25,148},{28,159},2.7,.42,0xa08591,.54);
        limb({-28,156},{-26,172},{-7,150},{-3,153},1.5,.2,0xb0a5b1,.34);
        limb({4,44},{-1,23},{-6,12},{-5,-17},1.34,.31,0xa492a4,.50);
        limb({7,68},{32,50},{28,5},{44,-9},2.7);
        limb({19,51},{34,39},{54,49},{53,15},1.16);
    }
    void caps(double left) {
        if(left<272)joinTrunk(0);
        if(left+488>1898)joinTrunk(1973.);
        if(left<1110&&left+488>860){
            // A thin broken top and its rounded left shoulder.
            move(1020,99);curve(1021,95,1027,94,1039,95);
            curve(1050,96,1071,90,1076,98);line(1074,99);line(1020,99);
            close();fill(0x372c4d);
            move(1021,98);curve(1035,95,1053,99,1072,96);stroke(1.06,0xdec1ab,.82);
            move(883,99);curve(897,95,903,99,926,98);stroke(1.04,0xffdfc5,.7);
            halo({915,143},37,26,0x15122c,.40);
        }
        if(left<575 && left+488>280) {
            limb({294,75},{300,72},{307,78},{313,143},.88,.38,0xf9d7c6,.72);
            limb({285,112},{292,123},{278,137},{292,157},1.28,.31,0x4b3e63,.55);
            halo({382,168},42,18,0x192244,.44);
            move(364,117);curve(382,116,407,117,420,118);stroke(.88,0xfde0ce,.78);
            move(471,115);curve(487,114,504,116,508,119);stroke(.86,0xffe5cd,.72);
        }
        if(left<1190 && left+488>1103){
            move(1143,134);curve(1145,120,1140,107,1140,99);stroke(.71,0x241931,.6);
            halo({1154,116},29,18,0x82779a,.23);
        }
        if(left+488>1770){
            halo({1821,140},41,39,0x4c4266,.18);
            move(1811,139);curve(1817,123,1824,115,1839,121);stroke(1.26,0x928098,.55);
        }
    }
    void anchors(double left){
        // Set the foot of the stone in the lit grass instead of painting
        // flat ends across the surface. The far side stays in shadow.
        struct Base{double x,y,rx;};
        for(auto [x,y,r]:std::initializer_list<Base>{
              {42,162,26},{134,173,64},{221,140,28},{296,154,46},
              {391,173,55},{479,177,54},{557,154,21},{620,148,18},{658,194,30},
              {700,168,25},{732,190,23},{842,121,37},{918,157,51},{1050,151,53},
              {1151,153,73},{1292,212,54},{1343,171,32},{1591,141,24},
              {1692,160,33},{1826,173,49},{1950,159,53}}){
            if(x-r>left+488||x+r<left)continue;
            halo({x,y},r,r*.37,0x14112d,.52);
            halo({x+2,y+3},r*.75,r*.18,0x11112b,.36);
            Random rng{uint32_t(x*89455)};
            for(int j=0;j<int(r*1.6);++j){
                double u=rng.between(-.75,.75);
                Point p{x+u*r,y+rng.between(-.043,.22)*r};
                double h=rng.between(2,7.4),lean=rng.between(-4,4);
                blade(p,p+Point{lean*.32,-h*.59},p+Point{lean,-h},rng.between(.73,2.4),
                      j%4?0x242344:0x99b4bd,j%4?.59:.27);
            }
        }
    }
};
} // namespace procession
