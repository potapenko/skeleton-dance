#pragma once
#include "score.hpp"

namespace stride {
inline double dotp(Point a,Point b) {return a.x*b.x+a.y*b.y;}
inline double length(Point a) {return std::sqrt(dotp(a,a));}

// The joints guide the contours only between drawings. Keep one topology
// at a time, including which thigh crosses the pelvis. Do not blend cels.
struct Turn {
    const Pose& drawing;
    Point registration;
    Rig target;
    bool still;
    double fittedSole=0,soleCorrection=0;
    static int contourKey(const Cue& cue) {
        // These two front-facing flashes interrupt the run on the beat.
        if(cue.drawing==2832 || cue.drawing==2857) return cue.drawing;
        return cue.drawing+(cue.phase()>.5);
    }
    Turn(const Score& score,const Cue& cue)
        :drawing(score.pose(contourKey(cue))),
         registration(score.key(contourKey(cue)).registration),
         still(!cue.phase() || score.key(cue.drawing).id==score.key(cue.drawing+1).id) {
        for(int i=0;i<Count;i++) target[i]=score.sample(cue.drawing,cue.phase(),i);
        constrain();
        if(!still) {
            plant(score,cue,ToeA);
            plant(score,cue,ToeB);
            ground(score,cue);
        }
    }
    void plant(const Score& score,const Cue& cue,int toe) {
        // Measure the support on the roll. On twos the camera can pause
        // while the figure continues to roll off a planted foot. Preserve
        // this observed residual as well as the pan, with no overshoot.
        int n=cue.drawing;
        auto onGround=[&](int j){return score.position(j,toe).y>=306.;};
        if(!onGround(n) || !onGround(n+1)) return;
        auto station=[&](int j) {
            int key=onGround(j)?j:std::clamp(j,n,n+1);
            Point p=score.position(key,toe)-score.key(key).pan;
            return Mark{double(j),p.x,p.y};
        };
        double t=cue.phase();
        Point foot=motion(n+t,{station(n-1),station(n),station(n+1),station(n+2)});
        Point support=foot+score.sample(n,t,Count);
        target[toe-1]=target[toe-1]+(support-target[toe]);
        target[toe]=support;
    }
    // Work in each bone's moving frame. At a crossing, the photographic
    // front switches in one exposure. The arc can approach the crossing,
    // but the hidden contour must never be pulled through its occluder.
    void constrain() {
        auto& source=drawing.pins;
        Point trunk=target[Pelvis]-source[Pelvis];
        for (int i : {ElbowA,ElbowB,KneeA,KneeB}) {
            Point base=i<=ElbowB ? target[Collar]-source[Collar] : trunk;
            double residual=0;
            for(int j=i;j<i+3;j++)
                residual=std::max(residual,length(target[j]-source[j]-base));
            double limit=i<=ElbowB ? 14. : 22.;
            double gain=limit/std::hypot(residual,limit);
            // The planted toe takes the motion of its photographed support.
            if(i>=KneeA && source[i+2].y>=306 && target[i+2].y>=306) gain=1.;
            for(int j=i;j<i+3;j++)
                target[j]=mix(source[j]+base,target[j],gain);
        }
    }
    template<class Transform>
    static double lowest(const Pose& cel,Transform transform) {
        double result=0;
        for(const auto& shape:cel.surface) for(auto p:shape)
            if(p.y>268.) result=std::max(result,transform(p).y);
        return result;
    }
    void ground(const Score& score,const Cue& cue) {
        // A pivot at the ankle still lets the *edge* of a rolling toe
        // penetrate the ground. Solve for that edge after fitting the bones.
        // Only constrain two successive low contacts, never the airborne leg.
        auto contactHeight=[&](int n) {
            const auto& key=score.key(n);
            return lowest(score.pose(n),[](Point p){return p;})+key.registration.y;
        };
        int n=cue.drawing;
        double lo=contactHeight(n),hi=contactHeight(n+1);
        if(std::min(lo,hi)<307. || std::abs(hi-lo)>6.) return;
        double t=cue.phase();
        double desired=score.sample(n,t,Count).y+
            lerp(lo-score.key(n).pan.y,hi-score.key(n+1).pan.y,t);
        fittedSole=lowest(drawing,[&](Point p){return articulate(p);});
        soleCorrection=desired-fittedSole;
    }
    Point bend(Point p) const {
        Point v=articulate(p);
        if(soleCorrection) v.y+=soleCorrection*range(v.y,fittedSole-33.,fittedSole);
        return v;
    }
    Point articulate(Point p) const {
        if (still) return p+registration;
        // A local rigid fit preserves widths at a joint, even on the fast
        // steps where linear skinning would shear the fingers or the toes.
        Point centre{},dest{};
        double weight=0,cosine=0,sine=0;
        for(int i=0;i<Count;i++) {
            Point v=drawing.pins[i]-p;
            double q=dotp(v,v)+307.;
            double w=1./(q*q);
            Point u=target[i]-p;
            centre=centre+v*w;
            dest=dest+u*w;
            weight+=w;
            cosine+=w*dotp(v,u);
            sine+=w*(v.x*u.y-v.y*u.x);
        }
        centre=centre*(1./weight);
        cosine-=dotp(centre,dest);
        sine-=centre.x*dest.y-centre.y*dest.x;
        double mag=std::max(1e-12,std::hypot(cosine,sine));
        Point v={cosine*centre.x-sine*centre.y,sine*centre.x+cosine*centre.y};
        return p+dest*(1./weight)-v*(1./mag);
    }
};

// The polyline samples are interpolation knots. Give a convex knuckle
// a short tangent, keeping the abrupt reversal in a gap or a tooth.
template<class Transform>
void trace(Brush& brush,const Outline& groups,Transform transform) {
    Loop points;
    for(const auto& group:groups) {
        points.clear();
        for(auto p:group) points.push_back(transform(p));
        size_t n=points.size();
        Point prev=points[n-1],start=points[0];
        brush.m(start);
        for(size_t i=0;i<n;i++) {
            Point b=points[(i+1)%n],c=points[(i+2)%n];
            Point u=b-start,v=start-prev,w=c-b;
            double d=length(u);
            auto handle=[&](Point v){
                double len=length(v);
                double weight=.34*std::clamp(1.+dotp(u,v)/std::max(.01,d*len),.12,1.);
                return (u+v)*(weight*d/std::max(.01,len+d));
            };
            brush.b(start+handle(v),b-handle(w),b);
            prev=start;
            start=b;
        }
        brush.close();
    }
}
struct Performer : Brush {
    explicit Performer(cairo_t* ctx):Brush(ctx) {}
    // Underpaint only the recessed surfaces. The photographed rim above
    // this ink determines each visible edge. Leave the open side of the
    // jaw and both pale eyes of the blink exposed.
    void recesses(const Turn& turn, Color pen) {
        auto hollow=[&](double x,double y,double w,double h,double angle=0.) {
            Point p=turn.bend({x,y});
            oval(p.x,p.y,w,h,angle);fill(pen);
        };
        auto n=turn.drawing.drawing;
        if(n>=2828 && n<=2832) {
            auto p=turn.drawing.pins[Chin];
            hollow(p.x-.4,p.y-7.,8.1,3.1);
        }
        switch(n) {
        case 2759: hollow(139.6,132.1,2.5,3.9,-18); break;
        case 2760: hollow(160,129,2.9,4.3,5); break;
        case 2765: hollow(261.5,148.,2.7,3.5); break;
        case 2776: hollow(160.,130.,2.95,3.8,15); break;
        case 2781: hollow(261.5,148.,2.6,3.6); break;
        case 2823: hollow(151.,127.,3.1,5.1,-26); break;
        case 2824: hollow(182.3,122.,3.6,5.4,-29); break;
        case 2833: hollow(228.2,99.2,5.25,5.7,21); break;
        case 2858: hollow(226.7,99.9,4.8,5.1,17);break;
        case 2886: hollow(280.,148.2,4.1,2.85);break;
        case 2888:
            // The pale centres are islands of ivory bounded by ink.
            // Both rings and the nose shut out the set behind the face.
            hollow(247.3,121.7,9.0,7.0,10);
            hollow(268.5,122.6,7.7,6.85,-10);
            hollow(259.7,127.6,5.25,5.1,-19);
            break;
        case 2892: hollow(202.6,111.4,3.85,3.95,24);break;
        case 2894: hollow(209.1,97.3,4.9,3.5,-33); break;
        case 2895: hollow(213.7,83.5,3.3,4.3,21);break;
        case 2917: hollow(202.7,26.9,4.35,3.8,-24);break;
        case 2918: hollow(200.3,30.6,4.4,3.6,-32);break;
        case 2919: hollow(194.8,38.3,4.85,3.6,-22);break;
        case 2921: hollow(191.8,60.2,4.1,3.65,-41);break;
        case 2922: hollow(190.5,75.,4.15,4.,-21);break;
        case 2925: hollow(205.,112.,4.7,3.9,-19);break;
        case 2926: hollow(209.6,98.,4.8,3.75,-20);break;
        case 2927: hollow(214.8,84.,3.9,4.5,21);break;
        case 2890:
            hollow(224.,116.,6.6,5.7,16);
            hollow(246.,116.,7.6,6.2,-18);
            break;
        case 2948: hollow(205.8,28.6,4.9,3.8,-29);break;
        case 2951: hollow(195.4,38.,4.55,4.2,-35);break;
        case 2952: hollow(191.7,50.,4.25,3.65,-29);break;
        case 2953: hollow(190.9,60.,4.55,3.45,-39);break;
        case 2954: hollow(190.2,74.,4.75,3.9,-36);break;
        case 2955:
            hollow(187.7,86.4,4.45,3.65,-31);
            hollow(190.5,94.3,3.1,3.65);
            break;
        case 2956: hollow(196.8,101.,4.35,3.9,-31);break;
        case 2957: hollow(205.,112.,4.,3.9,-19);break;
        }
    }
    void draw(const Turn& turn,bool pencil) {
        Layer save(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        auto rig=[&](Point p){return turn.bend(p);};
        const Color pen=pencil?0x111111:0x0a0820;
        recesses(turn,pen);
        trace(*this,turn.drawing.ink,rig);
        color(pen);
        cairo_fill_preserve(c);
        stroke(.95,pen);
        trace(*this,turn.drawing.surface,rig);
        color(pen);
        cairo_set_line_width(c,2.68);
        cairo_stroke_preserve(c);
        if(pencil) fill(0xe0e0e0);
        else {
            // One light across the crown, dental ridges and jaw. No separate
            // jaw paint or per-component highlights at the joins.
            Point skull=turn.bend(turn.drawing.pins[Dome]);
            Gradient bone(0,skull.y-28,0,329);
            bone.at(0,0xfff0ce);bone.at(.29,0xf5e1bf);
            bone.at(.65,0xead4b0);bone.at(.9,0xddc99f);bone.at(1,0xb5b5b7);
            cairo_set_source(c,bone.p);
            cairo_fill_preserve(c);
            cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
            fill(0xffffff);
            auto coverage=cairo_pop_group(c);
            Gradient ivory(skull.x-9,skull.y-13,61);
            ivory.at(0,0xfffce6);ivory.at(.55,0xffedc1,.87);
            ivory.at(.79,0xefceab,.44);ivory.at(1,0xb3afac,0.);
            cairo_set_source(c,ivory.p);cairo_mask(c,coverage);
            // Cast into the shell from the shadow side, stopping at every
            // opening between the ribs, fingers and toes.
            innerLight(coverage,{-.72,-1.1},0x68678b,.89);
            cairo_pattern_destroy(coverage);
        }
        auto [x,y,w,h]=turn.drawing.tread;
        if (w>0) {
            Layer keep(c);
            const Loop& pad=turn.drawing.surface.back();
            trace(*this,Outline{pad},rig);
            clip();
            auto a=rig({x,y}), b0=rig({x,y+h});
            Gradient shade(a.x,a.y,b0.x,b0.y);
            shade.at(0,pencil?0x8b8b8b:0xa09bad);
            shade.at(.46,pencil?0x909090:0x868199);
            shade.at(.6,pencil?0x636363:0x544d69);
            shade.at(.7,pencil?0xc8c8c8:0xe1c9a6);
            shade.at(1,pencil?0xe0e0e0:0xffefc7);
            paint(shade);
        }
        trace(*this,turn.drawing.accents,rig);
        fill(pen,.79);
        if(turn.drawing.drawing==2948) {
            // Near the crest the short jaw crease turns into the cheek
            // while the rear neck knob turns away from the key light.
            m(rig({230.4,43.0}));b(rig({232.2,40.6}),rig({234.4,36.5}),rig({236.7,34.2}));
            stroke(.92,pen,.84);
            m(rig({239.2,49.1}));b(rig({240.9,48.8}),rig({244.3,48.2}),rig({245.4,46.4}));
            stroke(1.12,pen,.89);
        }
    }
};
} // namespace stride
