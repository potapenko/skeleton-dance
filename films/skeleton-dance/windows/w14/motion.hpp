#pragma once
#include "curves.hpp"

namespace assignment {
inline int drawingKey(int k) {
    constexpr int holds[][2]={{3261,3265},{3265,3267},{3267,3269},{3269,3273},
        {3277,3295},{3295,3297},{3297,3299},{3299,3301},{3301,3307},
        {3310,3316},{3321,3326},{3333,3341},{3367,3382},{3385,3397}};
    for(auto& h:holds)if(h[0]<=k && k<h[1])return h[0];
    return k;
}

// A material point is carried by the closest joints. The local rotation is
// the least-squares rotation of the surrounding bones, not a blend of two
// filled drawings. Fall back to translation at a collapsed joint.
struct Gesture {
    int key;
    Ring source, target;
    Point centre,skull;
    double spin=0;
    bool still;

    static double angle(int k){
        return rad*track(k,{{3261,-18},{3269,-22},{3273,-8},{3275,-18},
             {3277,-7},{3297,0},{3301,2},{3310,-4},{3316,-16},{3318,6},
             {3321,24},{3326,40},{3328,66},{3330,85},{3331,95}});
    }

    Gesture(const Survey& survey,const Cue& cue) {
        int a=drawingKey(cue.drawing),z=drawingKey(cue.drawing+1);
        double f=cue.phase();
        still=(f==0 || a==z || cue.drawing==3332);
        if(still){f=0;z=a;}
        // The free hand disappears behind the chest and emerges on the
        // other side. Switch the visible order on the closer exposure.
        key=f>.5?z:a;
        // Never carry a rectangle cut by the camera into open space.
        if(!still && (a==3310 || a==3321))key=z;
        if(!still && (a==3320 || a==3328 || a==3330))key=a;
        const auto& left=survey.get(a,5).front();
        const auto& right=survey.get(z,5).front();
        source=survey.get(key,5).front();
        centre=source.back();
        skull=mix(left.back(),right.back(),f);
        spin=lerp(angle(a),angle(z),f)-angle(key);
        for(size_t i=0;i<source.size();++i){
            Point p=mix(left[i],right[i],f);
            if(i==7 && a<3326) p=source[i]; // no swinging leg behind stone
            if(i==4 && a>=3328 && z<=3330) p=source[i]; // far grip masked
            target.push_back(p);
        }
    }

    Point operator()(Point p) const {
        if(still)return p;
        const double r=norm(p-centre);
        const Point head=skull+turn(p-centre,spin);
        if(r<33 || (key>=3330 && r<39))return head;
        if(p.y>258 && key>=3326){
            // The cropped top of the shin stays at the stone. The toe,
            // not the proximal end, describes the long sliding arc.
            return p+(target[7]-source[7])*range(172-p.x,0,172-source[7].x);
        }
        std::array<double,9> w{};
        double total=0;
        Point x{},y{};
        for(size_t j=0;j<w.size();++j){
            if(j==7)continue;
            if(j==8 && key>=3330)continue;
            Point v=p-source[j];
            double d=dot2(v,v)+240;
            w[j]=1/(d*d);
            x=x+source[j]*w[j];
            y=y+target[j]*w[j];
            total+=w[j];
        }
        x=x*(1./total);y=y*(1./total);
        double cs=0,sn=0;
        for(size_t j=0;j<w.size();++j){
            Point u=source[j]-x,v=target[j]-y;
            cs+=w[j]*dot2(u,v);sn+=w[j]*(u.x*v.y-u.y*v.x);
        }
        Point bone=y+turn(p-x,std::clamp(std::atan2(sn,cs),-.37,.37));
        // Carry the loaded hand with the skull, without extending its
        // rigid region into the adjacent ribs at the crossover.
        return mix(head,bone,range(r,33,key==3318?49:59));
    }
};

// Separate the recoil from the expanding cloud. Use the same sequence
// of measured skull profiles in reverse. It is clipped by the feathers.
struct Flight {
    int key;
    Point centre;
    double scale;
    static Point place(double t) {
        return motion(t,{{3334,-34,262},{3335,17,250},{3336,66,238},
            {3337,112,227},{3338,148,220},{3339,180,216},{3340,209,215},
            {3341,238,215},{3342,250,212}});
    }
    explicit Flight(double t) {
        // Use the complete crown whenever the edge of the gate starts
        // to uncover the cropped side.
        key=std::clamp(int(std::round(t)),3335,3342);
        if(t>3335 && t<3336)key=3336;
        if(t>3341 && t<3342)key=3341;
        centre=place(t);
        scale=1.-(t-key)*.073;
    }
    Point operator()(Point p)const {return centre+(p-place(key))*scale;}
};

struct Scatter {
    Point origin;
    double expansion;
    int exposure;
    Point operator()(Point p)const {
        // Outward radial transport of the ink and enclosed openings.
        // Keep the outer boundary of a full cloud outside the gate.
        Point v=p-origin;
        double r=norm(v);
        double d=expansion*range(r,22.,96.);
        if(exposure>=3357 && exposure<=3360)
            d=expansion*std::min(1.,r/(10.+(exposure-3357)*13.));
        if(exposure>=3362) {
            // The pale gaps move outward. The support visible between
            // them cannot acquire the same velocity as a free feather.
            double support=window(p.x,129,166,319,347)*window(p.y,245,266,303,310);
            d*=1.-support;
        }
        return p+v*(d/std::max(1.,r));
    }
};
}
