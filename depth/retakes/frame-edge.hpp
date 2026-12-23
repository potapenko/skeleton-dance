#pragma once
#include "scene.hpp"
#include <vector>

namespace playphraseme::relief {
// A long, straight closure on the photographed edge describes the
// camera aperture. It is not another articulated side of the figure.
// Mark only consecutive stations actually on that boundary, then
// preserve the artist's motion along it and any motion out of view.
class CameraEdge {
    struct Span { int edge; double lo,hi; };
    std::vector<Span> cuts;
    Point registration;
    static double inside(Point p,int edge){
        return edge==0?p.y:edge==1?p.x:488.-p.x;
    }
    static double along(Point p,int edge){return edge==0?p.x:p.y;}
public:
    explicit CameraEdge(Point shift={}):registration(shift){}
    template<class Points,class At>
    void survey(const Points& points,At at,bool sides=false){
        const size_t count=points.size();
        if(count<3)return;
        for(int edge=0;edge<(sides?3:1);++edge){
            size_t first=0;
            auto on=[&](Point p){return std::abs(inside(p,edge))<=.55;};
            while(first<count && on(at(points[first])))++first;
            if(first==count)continue;
            double lo=1.e6,hi=-1.e6,flat=0.,previous=0.;
            for(size_t i=1;i<=count;++i){
                Point p=at(points[(first+i)%count]);
                if(on(p)){
                    double u=along(p,edge);
                    if(lo<=hi)flat=std::max(flat,std::abs(u-previous));
                    previous=u;
                    lo=std::min(lo,u);hi=std::max(hi,u);
                }else{
                    // The crown also has short, nearly level tangents
                    // when fully exposed. Only the long closure is a cut.
                    // At a side edge even a thin rib can be cropped.
                    if(edge?hi-lo>=2.:flat>=12.)cuts.push_back({edge,lo-.001,hi+.001});
                    lo=1.e6;hi=-1.e6;flat=0.;
                }
            }
        }
    }
    void survey(const std::vector<Point>& points){
        survey(points,[](Point p){return p;});
    }
    Point keep(Point input,Point moved)const{
        auto p=input-registration;
        for(auto e:cuts){
            const double u=along(p,e.edge),depth=inside(p,e.edge);
            if(u<e.lo||u>e.hi||std::abs(depth)>.55)continue;
            const double limit=std::min(0.,inside(input,e.edge));
            if(inside(moved,e.edge)<=std::max(0.,inside(input,e.edge)))continue;
            if(e.edge==0)moved.y=limit;
            else moved.x=e.edge==1?limit:488.-limit;
        }
        return moved;
    }
};
} // namespace playphraseme::relief
