#pragma once
#include "score.hpp"
#include <cmath>

namespace first_strikes {

using playphraseme::mix;
inline double dot(Point a, Point b) { return a.x*b.x+a.y*b.y; }
inline double length(Point a) { return std::hypot(a.x,a.y); }
inline Point turn(Point p, double t) {
    return {p.x*std::cos(t)-p.y*std::sin(t),p.y*std::cos(t)+p.x*std::sin(t)};
}

// The exposure nearest the sample owns discrete occlusions and the shape
// of the fingers. Transfer the pose in its local joint coordinates. There
// is no image blend or optical field in the projection.
struct Gesture {
    struct Link {
        Point a,b,da,db;
        double falloff;
        double angular;
    };
    std::array<Link,16> links{};
    int size=0;
    double phase=0.;
    Point offset{};
    bool anchored=true;

    void link(Point a, Point b, Point c, Point d, double radius) {
        Point s=b-a, t=d-c;
        double angle=std::atan2(s.x*t.y-s.y*t.x,dot(s,t));
        auto& segment=links.at(size++);
        segment={a,b,c-a,d-b,radius,angle};
    }
    static double progress(double t) {
        // A small ease on the approach to a contact, without
        // decelerating and stopping on every exposure.
        return t*(.86+.14*t*(3.-2.*t));
    }

    Gesture(const Sample& from,const Sample& to,double t,bool upper,int drawing) {
        phase=progress(t);
        offset=mix(upper?from.body:from.ground,upper?to.body:to.ground,t);
        if(t==0. || from.pose==to.pose) return;
        if(!upper) {
            if(drawing>=5425) return;
            const auto& a=from.partner;
            const auto& b=to.partner;
            auto attach=[&](int x,int y,double width) { link(a[x],a[y],b[x],b[y],width); };
            attach(0,0,32); attach(1,1,23); attach(2,3,24); attach(1,3,12);
            attach(2,6,17); attach(2,7,17);
            for(int j:{4,5}) {
                Point floor=j==4?Point{241,311}:Point{262,328};
                if(drawing<5417)attach(1,j,10);
                link(a[j],floor,b[j],floor,10);
            }
            attach(6,6,27); attach(7,7,23);
            anchored=false;
            integrate();
            return;
        }
        const auto& a=from.player;
        const auto& b=to.player;
        auto attach=[&](Joint x, Joint y,double width) {
            link(a[x],a[y],b[x],b[y],width);
        };
        attach(Head,Head,35); attach(Chest,Chest,29);
        attach(Chest,Hips,14); attach(Hips,Hips,22);
        attach(Hips,KneeL,12); attach(Hips,KneeR,12);
        attach(KneeL,AnkleL,11); attach(KneeR,AnkleR,11);
        attach(Shoulder,Elbow,10); attach(Elbow,Grip,9);
        attach(Chest,FarElbow,10); attach(FarElbow,FarGrip,10);
        attach(Grip,Grip,15); attach(FarGrip,FarGrip,15);
        // Never stretch a disappearing end through the front of the
        // hand. The end-on pose has no independently measurable shaft.
        for(auto [hand,tip]:{std::pair{Grip,Tip},std::pair{FarGrip,FarTip}})
            if(a[tip].x>0 && b[tip].x>0) attach(hand,tip,11);
        anchored=false;
        integrate();
    }

    Point desired(Point p) const {
        if(anchored)return {};
        Point move{};
        double total=0.;
        for(int i=0;i<size;++i) {
            const Link& s=links[i];
            Point axis=s.b-s.a;
            double sq=dot(axis,axis);
            double u=std::clamp(dot(p-s.a,axis)/std::max(sq,1.e-5),0.,1.);
            Point rel=p-mix(s.a,s.b,u);
            double d=dot(rel,rel)/(s.falloff*s.falloff);
            double k=1./(.17+d);
            double weight=k*k;
            Point shift=mix(s.da,s.db,u)*phase;
            if(sq>1.) {
                // Keep the swollen end on an arc about the hand. Preserve
                // the observed shortening instead of enforcing a fixed length.
                Point next=axis+s.db-s.da;
                double reach=std::max(1.,length(axis));
                Point arc=turn(axis,phase*s.angular)*(1.+phase*(length(next)/reach-1.));
                shift=shift+(arc-mix(axis,next,phase))*u;
                shift=shift+turn(rel,phase*s.angular)-rel;
            }
            move=move+shift*weight;
            total+=weight;
        }
        return move*(1./total);
    }

    // Displacements must remain single-valued through a projected crossing.
    // The two hands can exchange depth between drawings but an eyelid or
    // a row of teeth must not reverse orientation as this happens.
    static constexpr int pitch=7, cols=72, rows=54;
    std::array<Point,cols*rows> shift{};
    void integrate() {
        constexpr double step=pitch;
        for(int j=0; j<rows; ++j)
            for(int i=0; i<cols; ++i)
                shift[j*cols+i]=desired({i*step,j*step});
        auto limit=[&](int a,int b) {
            Point delta=shift[b]-shift[a];
            double distance=length(delta);
            if(distance<step*.315) return;
            Point adjust=delta*(.5*(1.-step*.315/distance));
            shift[b]=shift[b]-adjust;
            shift[a]=shift[a]+adjust;
        };
        // Bound the two columns of the Jacobian before sampling it. Work
        // in both directions to keep the long arcs symmetric on a return.
        for(int pass=0;pass<12;++pass) {
            for(int j=0; j<rows; ++j)
                for(int i=0; i<cols; ++i) {
                    int k=j*cols+i;
                    if(pass%2) k=cols*rows-1-k;
                    if(i)limit(k,k+(pass%2?1:-1));
                    if(j)limit(k,k+(pass%2?cols:-cols));
                }
        }
    }

    Point displacement(Point p) const {
        if(anchored)return {};
        double x=std::clamp(p.x/pitch,0.,double(cols)-1.001);
        double y=std::clamp(p.y/pitch,0.,double(rows)-1.001);
        int i=int(x),j=int(y),k=j*cols+i;
        return mix(mix(shift[k],shift[k+1],x-i),
                   mix(shift[k+cols],shift[k+cols+1],x-i),y-j);
    }
};
} // namespace first_strikes
