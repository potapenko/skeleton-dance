#pragma once
#include "../../films/skeleton-dance/windows/w24/pencil.hpp"

namespace laugh {
// The first three exposures cut the dome obliquely on its approach.
// A vertical extension of an already clipped endpoint flattens the
// temple just inside the frame. Continue the sides along the measured
// tangent instead. The two visits have slightly different registrations.
struct RisingDome : ExposureDrawing {
    struct Profile {
        int drawing;
        double l,r,belowL,belowR;
    };
    // Visible limits half a unit below the lens and four units further
    // into the picture, in the camera coordinates of each photograph.
    static const Profile* profile(int n){
        static constexpr Profile readings[]={
            {5922,185.5,297.5,177.5,304.5}, {5923,152.5,319.5,146.5,323.5},
            {5924,124.5,348.5,121.5,351.5}, {5958,125.5,351.5,121.5,352.5},
            {5959,153.5,316.5,147.5,322.5}, {5960,189.5,294.5,180.5,304.5},
            {6020,186.5,295.5,178.5,303.5}, {6021,151.5,321.5,146.5,326.5},
            {6022,126.5,350.5,122.5,352.5}, {6054,126.5,351.5,122.5,352.5},
            {6055,154.5,316.5,148.5,322.5}, {6056,187.5,297.5,179.5,305.5}
        };
        for(const auto& p:readings)if(n==p.drawing)return &p;
        return nullptr;
    }

    RisingDome(const Book& book,const Cue& cue):ExposureDrawing(book,cue){
        const int n=cue.drawing;
        double t=cue.phase();
        const auto& at=book.sample(n);
        const auto& next=book.sample(n+1);
        bool fixed=cue.held || at.id==next.id || t==0.;
        bool back=!fixed && t>.5;
        int chosen=n+int(back),other=n+int(!back);
        auto a=profile(chosen);
        if(!a)return;
        auto b=profile(other);
        const auto& page=book.sample(chosen);
        const auto& ink=*book.pose(chosen).find("crown");
        const auto& original=ink.lines.front();
        auto& path=parts[Crown].front().lines.front();
        Pose from(book.pose(chosen)),to(book.pose(fixed?chosen:other));
        double phase=fixed?0.:back?1.-t:t;
        Motion movement{from,to,phase,fixed?at.offset:mix(at.offset,next.offset,t)};
        auto project=[&](double Profile::*which,double y){
            Point edge{a->*which,y};
            if(!phase)return edge;
            if(b)return mix(edge,Point{b->*which,y},phase);
            return movement.place(ink,edge-page.offset);
        };
        auto upperL=project(&Profile::l,.5),upperR=project(&Profile::r,.5);
        auto lowerL=project(&Profile::belowL,4.5),lowerR=project(&Profile::belowR,4.5);
        // Join both measured limits to the continuous sides of the
        // moving skull. At a half-step the source for the visible flank
        // can switch before the clipped span. Bound the slope by the
        // secant so this switch cannot put a second angle in the temple.
        auto first=std::find_if(original.begin(),original.end(),[](Point p){return p.y<17.;});
        auto stop=std::find_if(first,original.end(),[](Point p){return p.y>=17.;});
        if(first==stop || stop==original.end() || original.back().y<17. ||
           path.size()!=original.size() || first->x>=std::prev(stop)->x)
            throw std::runtime_error("Unregistered upper arc of the laugh");
        const auto lo=size_t(first-original.begin()),hi=size_t(stop-original.begin());
        if(phase && b){
            // Both drawings touch the gate. Follow the opposite
            // drawing's side at the same height, in the same moving
            // frame. Otherwise the shoulder can wait until the
            // nearest drawing switches, even as the top advances.
            MarkedPath adjacent(*to.key.find("crown"),Motion{to,from,1.-phase,movement.shift});
            auto carry=[&](size_t i,int direction){
                for(size_t count=0;path[i].y<42.;++count){
                    if(count==path.size())throw std::runtime_error("Missing side of the crown");
                    Point& p=path[i];
                    auto x=section(adjacent,p.y,direction).x+direction;
                    p.x=lerp(p.x,x,phase*(1.-range(p.y,17.,42.)));
                    i=(i+path.size()+direction)%path.size();
                }
            };
            carry((lo+path.size()-1)%path.size(),-1);
            carry(hi,1);
        }
        auto side=[&](Point upper,Point lower,Point shoulder,Point nextSide){
            double rise=shoulder.y-upper.y;
            if(rise<=0.)throw std::runtime_error("Missing visible side of the crown");
            double reach=shoulder.x-upper.x,sign=reach>0.?1.:-1.;
            double secant=std::abs(reach)/rise;
            double away=sign*(nextSide.x-shoulder.x)/std::max(.1,nextSide.y-shoulder.y);
            double end=std::clamp(away,0.,secant);
            double slope=sign*(lower.x-upper.x)/(lower.y-upper.y);
            double start=std::clamp(slope,1.5*secant-.5*end,3.*secant-2.*end);
            Curve knots;
            knots.push_back(upper+Point{-sign*start*7.,-7.});
            knots.push_back(upper);
            for(double u:{.22,.48,.75}){
                double run=ease(u)*std::abs(reach)+rise*u*(1.-u)*(start*(1.-u)-end*u);
                knots.push_back(upper+Point{sign*run,rise*u});
            }
            return knots;
        };
        auto prev=lo+path.size();
        auto l=side(upperL,lowerL,path[(prev-1)%path.size()],path[(prev-2)%path.size()]);
        auto r=side(upperR,lowerR,path[hi],path[(hi+1)%path.size()]);
        auto start=path.erase(path.begin()+lo,path.begin()+hi);
        path.insert(start,r.begin(),r.end());
        path.insert(path.begin()+lo,l.rbegin(),l.rend());
        // The extension is outside the photograph. Preserve the existing
        // light box, both orbital pockets, the nasal cut and the teeth.
    }
};
} // namespace laugh

#define ExposureDrawing RisingDome
#include "../../films/skeleton-dance/windows/w24/program.hpp"
#undef ExposureDrawing
