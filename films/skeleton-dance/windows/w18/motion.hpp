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
    return p;
}

struct Motion {
    Skeleton from, to;
    Point shift;
    double amount;
    Motion(const Book& book, int n, int next, int id, double phase)
        : from(registered(book,n,id)),to(facing(book,n,next,id)),
          shift((to[1]-from[1])*.5+(to[2]-from[2])*.5),amount(phase) {}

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
        return p+(sum+shift*.003)*(amount/(mass+.003));
    }
};
} // namespace quartet
