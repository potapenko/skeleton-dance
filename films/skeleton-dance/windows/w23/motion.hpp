#pragma once
#include "poses.hpp"

namespace mallets {
inline double along(Point a,Point b) { return a.x*b.x+a.y*b.y; }
inline double length(Point p) {return std::hypot(p.x,p.y);}
inline double ramp(double u) {
    u=std::clamp(u,0.,1.);
    return u*u*(3.-2.*u);
}

// The lengths of the two arm bones really do change in projection.
// Let the joint centres travel, preserve transverse widths and roll
// the free end around the grip. Do not ease to a stop at each drawing.
class Action {
    Part part;
    const Cel& cel;
    std::array<Point,4> goal{};
    bool moving;

    static Point unitVector(Point p) { return p*(1./std::max(.001,length(p))); }
    static Point quarter(Point p) {return {-p.y,p.x};}
    static Point carried(Point p,Point a,Point b,Point u,Point v) {
        auto d=unitVector(b-a),normal=quarter(d);
        auto projected=unitVector(v-u);
        auto s=along(p-a,d)/std::max(.01,length(b-a));
        return mix(u,v,s)+quarter(projected)*along(p-a,normal);
    }
    Point limb(Point p,double seat) const {
        auto& q=cel.joints;
        Point fore=carried(p,q[1],q[2],goal[1],goal[2]);
        Point upper=carried(p,q[0],q[1],goal[0],goal[1]);
        auto upperRange=length(q[0]-q[1]),foreRange=length(q[1]-q[2]);
        auto blend=ramp(.5+((length(p-q[0])-upperRange)-(length(p-q[2])-foreRange))/29.);
        auto arm=mix(upper,fore,blend);
        // A folded stick can lie on the same projected axis as its
        // own forearm. Only the contour carrying its head may pivot
        // around the fist. In particular the humerus must never pivot
        // around the free end when the two shafts cross.
        double radius=length(p-q[2]);
        Point fist=p+(goal[2]-q[2]);
        Point wrist=mix(arm,fist,ramp((35.-radius)/20.));
        if (seat<0) return wrist;
        // Turn the whole shaft about the first exposed section just
        // outside the knuckles. Blending different fractions of its
        // rotation along the length would put a hook into the shaft.
        auto socket=unitVector(q[3]-q[2])*seat;
        return carried(p,q[2]+socket,q[3],goal[2]+socket,goal[3]);
    }
    Point bend(Point p) const {
        auto& q=cel.joints;
        Point pelvis=goal[2]-q[2], vertebra=goal[3]-q[3];
        if (p.y<q[2].y)
            return p+mix(vertebra,pelvis,ramp((p.y-q[3].y)/(q[2].y-q[3].y)));
        int knee=p.x<q[2].x?0:1;
        Point shift=goal[knee]-q[knee];
        if (p.y<q[knee].y)
            return p+mix(pelvis,shift,ramp((p.y-q[2].y)/(q[knee].y-q[2].y)));
        return p+shift*std::clamp((296.-p.y)/(296.-q[knee].y),0.,1.);
    }
public:
    Action(const Score& score,Part k,Cue cue)
        :part(k),cel(score.at(k,cue.drawing+(cue.phase()>.5 && k!=ticks))),
         moving(cue.phase()!=0 && !cel.joints.empty() &&
                &score.at(k,cue.drawing)!=&score.at(k,cue.drawing+1)) {
        if (!moving) return;
        const double a=cue.phase();
        auto& from=score.at(k,cue.drawing).joints;
        auto& to=score.at(k,cue.drawing+1).joints;
        auto& previous=score.at(k,cue.drawing-1).joints;
        auto& next=score.at(k,cue.drawing+2).joints;
        if (from.size()>goal.size() || from.size()!=to.size() ||
            from.size()!=previous.size() || from.size()!=next.size())
            throw std::runtime_error("Inconsistent w23 joints");
        for (size_t j=0;j<from.size();++j) {
            auto position=[&](double Point::*axis) {
                double l=previous[j].*axis, x=from[j].*axis, y=to[j].*axis, r=next[j].*axis;
                auto curve=playphraseme::track(a,{{-1,l},{0,x},{1,y},{2,r}});
                return .65*curve+.35*(x+(y-x)*a);
            };
            goal[j]={position(&Point::x),position(&Point::y)};
        }
        if (k==front || k==rear) {
            Point l=from[3]-from[2],r=to[3]-to[2];
            double dot=along(unitVector(l),unitVector(r));
            if (dot>-.65 && std::min(length(l),length(r))>15.) {
                // An exposed end on a fast downbeat leads through the arc.
                // The tangent goes through both endpoints exactly.
                double angle=std::atan2(along(quarter(l),r),along(l,r))*a;
                Point ray=unitVector(l)*std::cos(angle)+quarter(unitVector(l))*std::sin(angle);
                goal[3]=mix(goal[3],goal[2]+ray*((1-a)*length(l)+a*length(r)),.69);
            }
        }
    }
    const Cel& drawing() const {return cel;}
    Point joint(size_t index) const {
        return moving?goal.at(index):cel.joints.at(index);
    }
    double grip(const Contour& curve) const {
        if (!moving || (part!=front && part!=rear)) return -1.;
        const auto& q=cel.joints;
        double arm=length(q[3]-q[2]);
        if (arm<11.) return -1.;
        Point direction=unitVector(q[3]-q[2]);
        bool head=false;
        double low=arm;
        for (auto p:curve.points) {
            if (length(p-q[3])<11.) head=true;
            auto position=along(p-q[2],direction);
            if (std::abs(along(p-q[2],quarter(direction)))>21. ||
                position< -17. || position>arm+15.) return -1.;
            low=std::min(low,position);
        }
        return head?std::clamp(low+1.,0.,arm*.54):-1.;
    }
    Point operator()(Point p,double seat=-1.) const {
        if (!moving)return p;
        const auto& q=cel.joints;
        switch (part) {
            case stance:return bend(p);
            case rear:case front:return limb(p,seat);
            case nod: {
                auto h=goal[0]-q[0],jaw=goal[1]-q[1];
                // The neck joins the back while the crown dips forward.
                double attach=ramp((p.x-399.)/21.);
                return p+mix(h,jaw,ramp((p.y-q[0].y)/(q[1].y-q[0].y)))*attach;
            }
            default:return p+(goal[0]-q[0]);
        }
    }
};
} // namespace mallets
