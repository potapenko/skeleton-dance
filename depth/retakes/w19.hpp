#pragma once
#include "tablet.hpp"
#include "frame-edge.hpp"
#include "../../films/skeleton-dance/windows/w19/score.hpp"

namespace over_the_head {
// Each edge knot has two independent tangents. Keep the part parallel
// to the gate. The real opening and the clearance on release are still
// given by the original complete drawing on the other side.
class ProjectedScore : public Score {
    std::vector<Contour> drawing;
    int shown=-1;
    static std::vector<double> temple(const Contour& loop){
        const size_t count=loop.knots.size();
        std::vector<double> freedom(count,1.);
        auto at=[&](size_t i){return loop.knots[i%count].pose(0.);};
        // Follow the arc on each side of the cut. The socket can turn
        // back up to the same height. Its contour has already travelled
        // around the temple and must keep its own velocity.
        auto side=[&](size_t first,size_t step){
            double length=0.;
            for(size_t j=1;j<count;++j){
                Point delta=at(first+j*step)-at(first+(j-1)*step);
                length+=std::hypot(delta.x,delta.y);
                if(length>=10.)break;
                auto& f=freedom[(first+j*step)%count];
                f=std::min(f,playphraseme::range(length,0.,10.));
            }
        };
        for(size_t i=0;i<count;++i){
            Point p=at(i),q=at(i+1);
            // Some of the last returns only clip a short, exactly
            // horizontal stretch on the first sampled line. The smaller
            // arcs that curve down before reaching it are complete.
            if((std::abs(p.y)<=.55 && std::abs(q.y)<=.55 && std::abs(p.x-q.x)>=12.) ||
               (p.y==q.y && p.y<=.02 && std::abs(p.x-q.x)>=8.)){
                freedom[i]=freedom[(i+1)%count]=0.;
                side(i,count-1);
                side(i+1,1);
            }
        }
        return freedom;
    }
    // The first clear pose has uninterrupted sky between the cranium
    // and the edge. Exclude the isolated deposit on this sheet only.
    void clearSky(){
        auto& mark=drawing.at(206);
        if(mark.material!=1 || mark.subject!=3 || mark.knots.size()!=14 ||
           !std::all_of(mark.knots.begin(),mark.knots.end(),[](const Knot& k){
               auto p=k.pose(0.);
               return p.x>=459. && p.x<=464. && p.y>=99. && p.y<108.;
           }))throw std::runtime_error("Changed sky beside the right head");
        drawing.erase(drawing.begin()+206);
    }
public:
    const std::vector<Contour>& page(int n){
        if(shown==n)return drawing;
        drawing=Score::page(n);
        if(n==4600)clearSky();
        for(auto& loop:drawing){
            auto freedom=temple(loop);
            playphraseme::relief::CameraEdge frame;
            frame.survey(loop.knots,[](const Knot& k){return k.pose(0);},true);
            for(size_t i=0;i<loop.knots.size();++i){
                auto& k=loop.knots[i];
                Point p=k.pose(0);
                auto tangent=[&](double t){
                    Point q=frame.keep(p,k.pose(t));
                    // Blend the normal velocity along the two temples.
                    // A single pinned knot leaves a vertical step on the
                    // way down. The eye and jaw keep their own velocities.
                    if(freedom[i]<1. && q.y>p.y)
                        q.y=playphraseme::lerp(p.y,q.y,freedom[i]);
                    return (q-p)*64.;
                };
                auto a=tangent(-1.),b=tangent(1.);
                k.beforeX=int16_t(std::lround(a.x));k.beforeY=int16_t(std::lround(a.y));
                k.afterX=int16_t(std::lround(b.x));k.afterY=int16_t(std::lround(b.y));
            }
        }
        shown=n;
        return drawing;
    }
};
} // namespace over_the_head
#include "../../films/skeleton-dance/windows/w19/ivory.hpp"
#include "turn-light.hpp"
#define ivory turn::light
#define Score ProjectedScore
#define Stage ReflectingTablet
#include "../../films/skeleton-dance/windows/w19/program.hpp"
#undef Score
#undef ivory
#ifndef PLAYPHRASEME_EMPTY
#undef Stage
#endif

#include "performer-light.hpp"
