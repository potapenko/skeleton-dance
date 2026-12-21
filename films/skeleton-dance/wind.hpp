#pragma once
#include "clock.hpp"
namespace cats {
// Repeated gust measured across the unobstructed cycles. Each row holds
// the fork, tip, stem heights, then the two independent lines of the twig.
// Positions are on the 488 x 360 camera grid. No pose or background image.
struct Wind {
    using Row=std::array<double,16>;
    static constexpr std::array<Row,16> sweep={{
        {168,294,28,23,28,42, 39,28,28,34,39, 47,43,42,47,51},
        {177,311,33,33,28,37, 38,33,30,30,34, 45,45,40,39,46},
        {195,319,33,38,32,33, 36,39,35,32,35, 44,48,46,44,46},
        {204,331,29,38,40,34, 32,37,44,39,34, 40,47,53,49,46},
        {225,342,29,37,45,38, 33,36,42,42,37, 39,46,54,55,49},
        {238,353,29,31,47,44, 32,29,37,43,47, 43,42,48,53,55},
        {247,366,37,32,40,49, 41,36,35,41,45, 50,45,45,51,56},
        {253,374,40,42,36,45, 45,41,36,39,44, 52,49,45,49,57},
        {250,365,35,40,44,38, 36,39,45,41,40, 43,50,53,50,53},
        {240,353,42,32,41,39, 29,28,37,44,47, 38,38,48,55,54},
        {220,342,39,41,35,43, 41,36,33,37,40, 51,48,43,47,53},
        {202,329,30,38,42,34, 32,38,44,39,35, 40,47,52,49,47},
        {179,319,36,29,34,44, 38,28,35,40,36, 44,39,44,51,47},
        {161,305,41,37,28,27, 35,40,33,30,37, 41,49,42,40,53},
        {159,285,30,35,35,30, 28,33,39,37,36, 34,41,50,49,47},
        {152,280,22,21,32,39, 30,23,32,42,40, 39,35,40,51,54}
    }};
    Row row{};
    explicit Wind(double f) {
        double q=std::fmod(f-2110.,16.);
        if(q<0.)q+=16.;
        int index=int(q);
        for(int k=0;k<16;++k){
            auto v=[&](int j){return sweep[(index+j+16)%16][k];};
            row[k]=track(q-index,{{-1,v(-1)},{0,v(0)},{1,v(1)},{2,v(2)}});
        }
    }
    void stroke(Brush& d,int first,int count,Point base,double x,double width){
        std::array<Point,6> dots;
        dots[0]=base;
        for(int i=1;i<=count;++i)dots[i]={lerp(base.x,x,double(i)/count),row[first+i-1]};
        d.m(base);
        for(int i=1;i<=count;++i) {
            Point p=dots[i-1],q=dots[i];
            Point u=i>1?(q-dots[i-2])*(1./6.):(q-p)*(1./3.);
            Point v=i<count?(dots[i+1]-p)*(1./6.):(q-p)*(1./3.);
            d.b(p+u,q-v,q);
        }
        d.stroke(width,0x15112d);
    }
    void fork(Brush& d) {
        stroke(d,2,4,{65,44},row[0],1.72);
        for(int j=0;j<2;++j) {
            int k=6+5*j;
            double x=row[1]+(j?1.8:-1.8);
            stroke(d,k,5,{row[0],row[5]},x,j?1.22:1.46);
            d.oval(x,row[k+4],8.,3.7,std::clamp((row[k+4]-row[k+3])*2.,-23.,23.));
            d.fill(0x18122d);
            d.oval(lerp(row[0],x,.38)+9.*j,row[7]-1.1,6.7,3.1,j?16.:-26.);
            d.fill(0x180f30);
        }
    }
};
}
