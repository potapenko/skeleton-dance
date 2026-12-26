#pragma once
#include "scene.hpp"
#include <vector>

namespace playphraseme::relief {
// Some sheets extend a cropped contour beyond the film. Others close
// it just inside the final line of the scan. Read the run on its own
// registration. Keep the parallel component of the original motion.
// Ease the perpendicular component back into the limb away from the cut.
class CroppedPath {
public:
    enum Side { Top, Left, Right, Bottom };
private:
    struct Run { Side side; double low,high,cut,reach; };
    std::vector<Run> runs;
    static double distance(Point p,Side s){
        switch(s){
            case Top:return p.y;
            case Left:return p.x;
            case Right:return 488.-p.x;
            case Bottom:return 360.-p.y;
        }
        throw std::invalid_argument("Unknown camera edge");
    }
    static double along(Point p,Side s){return s==Top||s==Bottom?p.x:p.y;}
public:
    void observe(const std::vector<Point>& ring,Side s,double cut,double span,double reach){
        if(ring.size()<3)return;
        Point prev=ring.back();
        for(Point p:ring){
            double a=along(prev,s),b=along(p,s);
            if(std::max(distance(p,s),distance(prev,s))<=cut && std::abs(a-b)>=span)
                runs.push_back({s,std::min(a,b),std::max(a,b),cut,reach});
            prev=p;
        }
    }
    Point expose(Point origin,Point moved)const{
        double adjust[4]={};
        for(auto run:runs){
            double from=distance(origin,run.side),now=distance(moved,run.side);
            if(now<=std::max(0.,from) || from>=run.reach)continue;
            double u=along(origin,run.side);
            double across=std::max(run.low-u,u-run.high);
            double influence=(1.-range(from,run.cut,run.reach))*(1.-range(across,0.,run.reach));
            auto& amount=adjust[run.side];
            double end=from-std::clamp(from,0.,run.cut);
            amount=std::max(amount,influence*(now-end));
        }
        return moved+Point{adjust[Right]-adjust[Left],adjust[Bottom]-adjust[Top]};
    }
};
} // namespace playphraseme::relief
