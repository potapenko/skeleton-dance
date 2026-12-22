#pragma once
#include "book.hpp"

namespace quartet {

inline double length2(Point p) {return p.x*p.x+p.y*p.y;}
inline double dot2(Point p, Point q) {return p.x*q.x+p.y*q.y;}

inline int identity(int slot, const Exposure& e) {
    return (slot + 4 - e.quarter) % 4;
}

inline Skeleton registered(const Book& book, int n, int id) {
    const auto& page=book[n];
    Skeleton p=book.pose(n).cast[(id+page.quarter)%4];
    for (auto& v : p) v=page.camera(v);
    return p;
}

// The exercise changes handedness at a quarter turn. Match the two
// adjoining skeletons by the complete pair of chains, never by individual
// vertices. Keep elbows attached to their wrists and heels to their toes.
inline void exchange(Skeleton& p,int index,int count) {
    for (int i=index;i<index+count;i++) std::swap(p[i],p[i+count]);
}
inline Skeleton facing(const Book& book, int n, int other, int id) {
    auto p=registered(book,other,id);
    if (book[n].quarter!=book[other].quarter) {
        int role=(id+book[n].quarter)%4;
        if ((book[other].quarter+4-book[n].quarter)%4==3)
            role=(role+3)%4;
        if (role==0 || role==2) exchange(p,3,2);
    }
    // At the release the outside right hand swings above the skull.
    // Its arm becomes the first chain in the subsequent spinning poses.
    if (id==3 && std::min(n,other)==4428 && std::max(n,other)==4429)
        exchange(p,3,2);
    return p;
}

struct Motion {
    Skeleton from, to;
    Point shift;
    double amount, cosine, sine, proximity;
    bool locked[2]{};
    Motion(const Book& book, int n, int next, int id, double phase)
        : from(registered(book,n,id)),to(facing(book,n,next,id)),
          shift((to[1]-from[1])*.5+(to[2]-from[2])*.5),amount(phase) {
        Point axis=from[2]-from[0], target=to[2]-to[0];
        double angle=std::atan2(axis.x*target.y-axis.y*target.x,dot2(axis,target));
        cosine=std::cos(angle);
        sine=std::sin(angle);
        proximity=unit((std::sqrt(length2(axis))-81.)/29.);
        // A recorded grip can persist between two poses. Its shared
        // palm moves as one unit until the two wrist paths diverge.
        if (!phase) return;
        for (int partner=0; partner<4; ++partner) if (partner!=id) {
            Skeleton p=registered(book,n,partner),q=facing(book,n,next,partner);
            for (int i : {4,6}) for (int j : {4,6})
                if (length2(from[i]-p[j])<.01 && length2(to[i]-q[j])<.01)
                    locked[i==6]=true;
        }
    }

    Point operator()(Point p) const {
        if (!amount) return p;
        Point sum={0,0};
        double mass=0.;
        auto add=[&](Point move,double d2,double radius,double scale) {
            double w=radius*radius/(radius*radius+d2);
            w=w*w*w*scale;
            sum=sum+move*w;
            mass+=w;
        };
        auto follow=[&](int j,double size,double weight) {
            add(to[j]-from[j],length2(p-from[j]),size,weight);
        };
        follow(0,20,6);
        follow(1,24,4);
        follow(2,18,4);
        for (int j : {3,5,7,10}) {
            bool arm=j<7;
            int base=arm?1:2;
            for (int k=j;k<=j+(arm?1:2);k++) {
                Point d=from[k]-from[base];
                double t=unit(dot2(p-from[base],d)/std::max(.01,length2(d)));
                Point at=mix(from[base],from[k],t);
                Point target=mix(to[base],to[k],t);
                add(target-at,length2(p-at),arm?11:9,(k==j?.35+.65*t:1.)*5.);
                if (k==j+1 && arm) follow(k,12,11);
                if (k==j+2) follow(k,9,4);
                base=k;
            }
        }
        Point step=(sum+shift*.003)*(1./(mass+.003));
        // When an elbow passes behind a cage it must not pull the ribs
        // across the sternum. Carry the skull and thorax from their
        // centres, keeping the tilt of the axis between the two poses.
        auto body=[&](int j,double rx,double ry,double dy,double strength) {
            Point at=p-from[j], local=at-Point{0,dy};
            double d=local.x*local.x/(rx*rx)+local.y*local.y/(ry*ry);
            if (d>2.25) return;
            Point rigid={at.x*cosine-at.y*sine,at.x*sine+at.y*cosine};
            Point roll=to[j]-from[j]+(rigid-at)*(j==1?.8:.35);
            step=mix(step,roll,strength*ease(unit((2.25-d)/1.55)));
        };
        body(2,16+4*proximity,13+5*proximity,0,.80);
        body(1,22+5*proximity,24+6*proximity,0,1.);
        body(0,17+3*proximity,20+4*proximity,4,1.);
        for (int i : {4,6}) if (locked[i==6]) {
            double w=ease(unit((400.-length2(p-from[i]))/300.));
            step=mix(step,to[i]-from[i],w);
        }
        return p+step*amount;
    }
};
} // namespace quartet
