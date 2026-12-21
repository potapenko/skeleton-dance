#pragma once
#include "shaft.hpp"

namespace owl {
// Each entry describes the preening edge at a feather tip and the depth
// of the notch behind it. A resting edge can have zero relief. Left and
// right are separate performances in the photographed camera coordinates.
struct FlightFeather {double x,y,depth;};
using Flank=std::array<FlightFeather,10>;
struct Plumage {Flank left,right;};

inline constexpr Plumage resting={
    {{{219,177,0},{205,186,0},{197.8,199.8,3.3},{199,218.6,1.9},
      {202.6,233,0},{207.8,251.6,2.64},{215.7,263.5,1.2},{221,268,0},
      {226,273,0},{231,279,0}}},
    {{{271,176,0},{286,184,0},{293,195,2.2},{293,215,0},
      {291.7,233.6,3.16},{284,249,.9},{280,259.6,2.2},{273,266,0},
      {268,272,0},{260,279,0}}}
};
inline constexpr Plumage inhaling={
    {{{217,157,0},{198.6,164,2.45},{185.6,179.5,3.2},{181.7,196.4,2.7},
      {183.7,207.5,0},{186,224,1.3},{190,237,2.4},{203,259,2.2},
      {212,269,0},{229,279,0}}},
    {{{270,157,0},{295,166.6,2.5},{305.3,178.,0},{309,201,0},
      {309,217,3.2},{302,235,.9},{296,247,2.4},{286,261,1.65},
      {274,270,0},{260,279,0}}}
};
inline constexpr Plumage full={
    {{{206,129.3,0},{176.4,142.6,3.51},{165.4,156.3,2.8},{159.9,180.3,2.71},
      {159.8,194.5,1.63},{159.9,210.4,2.16},{163.,221.4,2.35},{168.,232.1,2.4},
      {184.2,252.7,1.26},{218,273.5,0}}},
    {{{276,129,0},{310.1,143.5,.69},{324.3,155.3,.62},{329,171.,.86},
      {332.35,196.3,3.63},{328.8,212.2,1.76},{324.6,224.7,1.91},{316.15,242.1,2.51},
      {310.3,248.2,1.7},{270,274,0}}}
};
// On the repeated answer the source alternates pairs of smooth and
// bristling drawings. In the latter the left flank shows ten returns,
// the right eight. Their spacing and the last shallow tips differ.
inline constexpr Plumage tucked={
    {{{228,172,0},{216.2,186,0},{211.4,198.8,0},{210.5,208.7,0},
      {210.4,217.6,0},{210.8,228,0},{212.4,237,0},{214.1,246.1,0},
      {216.8,253,0},{219.3,260,0}}},
    {{{270,168,0},{287.8,181,0},{291.6,193,0},{290.7,205.1,0},{288.3,216.7,0},
      {286.,225.5,0},{283.,234.,0},{281.6,244.3,0},{277,255.5,0},{270.1,268.,0}}}
};
inline constexpr Plumage bristling={
    {{{214.76,175.43,3.51},{207.73,187.17,2.18},{203.8,198.2,3.5},{202.1,209.,3.85},
      {203.1,217.7,3.14},{204.1,228.55,3.05},{205.72,238.,1.87},
      {207.42,246.35,3.48},{211.8,253.5,2.79},{215.3,260.1,1.67}}},
    {{{279.2,170.8,0},{295.5,182.6,2.11},{298.5,194.2,3.69},{297.05,206.25,3.9},
      {294.5,217.1,3.12},{292.7,226.2,3.1},{289.9,234.6,1.87},
      {288.,244.12,2.78},{284.2,255.4,2.55},{278.,264.,0}}}
};
inline double flutter(double f) {
    if(f<607.||f>=639.)return 0.;
    double beat=std::fmod(f-606.,4.);
    return window(beat,1.,2.,3.,4.);
}
inline double inhaleTime(double t) {
    if(t<575.||t>=590.)return t;
    // The growing chest is exposed twice per drawing. Key both sides of
    // the hold and never move the landing or close the left lid early.
    double j=std::floor((t-575.)/2.);
    double phase=t-575.-2.*j;
    return 575.+2.*j+2.*track(phase,{{0,0},{1,.93},{2,1.}});
}
struct Wings: Brush {
    explicit Wings(cairo_t* ctx):Brush(ctx){}
    static FlightFeather transition(FlightFeather a,FlightFeather b,double q) {
        return {lerp(a.x,b.x,q),lerp(a.y,b.y,q),lerp(a.depth,b.depth,q)};
    }
    static FlightFeather sample(double f,bool right,size_t i){
        auto tip=[&](const Plumage& pose){return (right?pose.right:pose.left)[i];};
        if(f<=581.){
            return transition(tip(resting),tip(inhaling),unit((inhaleTime(f)-575.)/6.));
        }
        if(f<=598.)return transition(tip(inhaling),tip(full),unit((inhaleTime(f)-581.)/9.));
        if(f<606.) {
            const double q=(f-598.)/8.;
            FlightFeather a=tip(full),b=tip(tucked);
            auto v=transition(a,b,q);
            // The shoulders drop after the widest part has started to recede.
            v.y-=std::sin(q*pi)*4.3;
            return v;
        }
        return transition(tip(tucked),tip(bristling),flutter(f));
    }
    static FlightFeather driven(const Cue& time,bool right,size_t i,bool dynamics) {
        auto p=sample(time.pose(),right,i);
        if(!dynamics||!time.step||time.held)return p;
        auto u=sample(time.drawing,right,i),v=sample(time.drawing+1.,right,i);
        Shaft f=Shaft::follow(time,right,i,{u.x,u.y},{v.x,v.y},{p.x,p.y},p.depth);
        p.x=f.tip.x;p.y=f.tip.y;
        return p;
    }
    void draw(const Cue& time,double crown,bool dynamics) {
        const double f=time.pose();
        for(int side:{-1,1}){
            Point top{246.,crown+4.},last=top;
            m(top);
            for(size_t i=0;i<10;++i){
                FlightFeather tip=driven(time,side==1,i,dynamics);
                Point current{tip.x,tip.y};
                Point v=current-last;
                double curvature=std::min(3.1,std::abs(v.y)*.081);
                if(i==0){
                    b(last+Point{.48*v.x,0},current-Point{.22*v.x,.22*v.y},current);
                }else{
                    double wx=(i==1?2.3:i==2?1.84:1.)*curvature;
                    if(f<=606.&&i>=8)wx*=2.12;
                    double round=range(f,598.,606.)*.34;
                    b(last+Point{v.x*.33+side*wx,v.y*(.22+.11*round)},
                      current+Point{-.19*v.x+side*wx*.68,-.33*v.y},current);
                }
                // Tilt each barb toward the next feather. The tips at the
                // shoulder would disappear under the following arc if both
                // were bent in the same direction as the lower ones.
                double drop=v.x*side>0. ? .35 : -.14;
                Point edge=current+Point{-side*tip.depth,drop*tip.depth};
                if(tip.depth>0.) {
                    // A feather bends back from its tip. The following
                    // feather starts in the shade of this short return.
                    b(current+Point{.18*side,.34},mix(current,edge,.23)+Point{-.1*side,.25},edge);
                }
                last=edge;
            }
            if(f>=606.) {
                b(last+Point{-side*3.,7.1},Point{246.+side*21.,275.},Point{246.+side*14.,279.});
                l({246.,282.});
            }else b(last+Point{-.33*side*(std::abs(246.-last.x)),5.},{248.,282.},{246.,282.});
            close();fill(0xffffff);
        }
        cairo_rectangle(c,243.,crown+6.,6.,273.-crown);
        fill(0xffffff);
    }
};
} // namespace owl
