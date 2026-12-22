#pragma once
#include "book.hpp"

namespace landing {
inline double dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline Point quarter(Point a){return {-a.y,a.x};}
inline double length(Point a){return std::hypot(a.x,a.y);}
inline double angle(Point a,Point b){return std::atan2(dot(quarter(a),b),dot(a,b));}
inline Point rotate(Point a,double rad){return a*std::cos(rad)+quarter(a)*std::sin(rad);}

// Match the support first. Tangents stop at a stationary joint or reversal.
// During the roll the two opposed grips travel on arcs round the centre,
// with the compression and translation of the actual ellipse preserved.
class Passage {
    struct Driver {
        Point origin, displacement;
        double strength, radius;
    };
    std::vector<Driver> control;
    const Anchor& source;
    bool fixed;
    double turn=0;
    Point centre{};
    Point rigid(Point p)const{
        return turn==0?p:centre+rotate(p-centre,turn);
    }
    void add(Point a,Point b,double strength,double radius) {
        Point base=rigid(a);
        control.push_back({base,b-base,strength,radius*radius});
    }
public:
    Pair pose{};
    const Cel& drawing;
    Passage(const Book& book,const Cue& cue)
        :source(book.at(cue.drawing+(cue.phase()>.5))),
         fixed(cue.phase()==0 || book.at(cue.drawing).key==book.at(cue.drawing+1).key),
         drawing(book.picture(source)) {
        const int n=cue.drawing;
        const auto& a=book.at(n);
        const auto& b=book.at(n+1);
        if(n<5134 || n>=5389 || cue.globalFrame!=a.frame+cue.step)
            throw std::out_of_range("Unregistered landing cue");
        if(fixed) {pose=a.actors; return;}
        const auto& prev=book.at(n-1);
        const auto& next=book.at(n+2);
        const double t=cue.phase(), span=b.frame-a.frame;
        bool rolling=n>=5314&&n<5353;
        if(rolling) {
            centre=(source.actors[0][4]+source.actors[1][4])*.5;
            turn=angle(a.actors[0][4]-a.actors[1][4],b.actors[0][4]-b.actors[1][4]);
            turn*=t-(cue.phase()>.5);
        }
        for(int actor=0;actor<2;++actor) {
            const auto& bones=source.actors[actor];
            auto& now=pose[actor];
            for(int i=0;i<15;++i) {
                Point p=prev.actors[actor][i],u=a.actors[actor][i],v=b.actors[actor][i],q=next.actors[actor][i];
                auto channel=[&](double Point::* member){
                    // For a moving interval use its actual length on the 60 Hz
                    // clock. Repeated drawings remain still up to their release.
                    double l=prev.frame<a.frame?prev.frame:a.frame-span;
                    double r=next.frame>b.frame?next.frame:b.frame+span;
                    return track(cue.globalFrame,{{l,p.*member},{double(a.frame),u.*member},
                              {double(b.frame),v.*member},{r,q.*member}});
                };
                now[i]={channel(&Point::x),channel(&Point::y)};
            }
            if(n<5311) {
                // The long open fingers pivot at the wrist. A simple chord
                // would shorten them visibly through the fast downbeat.
                if(actor==1)for(int tip:{5,11}){
                    Point left=a.actors[actor][tip]-a.actors[actor][tip-1];
                    Point right=b.actors[actor][tip]-b.actors[actor][tip-1];
                    if(length(left)>15&&length(right)>15)
                        now[tip]=now[tip-1]+rotate(left,angle(left,right)*t)*
                                 lerp(1.,length(right)/length(left),t);
                }
            }
            for(int i=0;i<15;++i){
                double strength=i==0?3.5:i<3?2.6:i==4||i==7||i==10||i==13?1.8:1.;
                add(bones[i],now[i],strength,i<3?13.:9.);
            }
            for(auto joint: {std::pair{1,2},{1,3},{3,4},{4,5},{2,6},{6,7},{7,8},
                              {1,9},{9,10},{10,11},{2,12},{12,13},{13,14}}) {
                auto [i,j]=joint;
                if(length(bones[i]-bones[j])>26.)
                    add(mix(bones[i],bones[j],.5),mix(now[i],now[j],.5),.68,12.);
            }
        }
    }
    int key()const{return source.key;}
    // Repeated ring drawings exchange the performers. The mapping is
    // its own inverse, including when asking for an isolated pen layer.
    int actorIndex(int index)const{return index^source.exchange;}
    int actor(const Facet& part)const{return actorIndex(part.actor);}
    Point map(Point p)const {
        p=p+source.shift;
        if(fixed)return p;
        // The right performer is still while the left one leans in.
        if(source.key>=5373 && p.y>255 && p.x>289)return p;
        Point base=rigid(p),delta{};
        double sum=0;
        // One continuous field on the projected joints keeps the ink on
        // both sides of a contact coincident. No opacity cross-fade.
        for(auto& d:control){
            Point v=base-d.origin;
            double w=1./(d.radius+dot(v,v));
            w*=w*d.strength;
            delta=delta+d.displacement*w; sum+=w;
        }
        return base+delta*(1./sum);
    }
};
} // namespace landing
