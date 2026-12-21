#pragma once
#include "performance.hpp"

namespace playphraseme::gust {

// Two passes of the same flight animation. The little shapes whirl, open
// into scalloped wings, then fold or bank. A bat crossing the disc retains
// its pigment when the sky changes behind it. No sky samples enter the bat.
struct Flock : Brush {
    const Cue& cue;
    const bool flat;
    Flock(cairo_t* ctx,const Cue& t,bool unlit):Brush(ctx),cue(t),flat(unlit){}

    enum Stroke {
        Closed, Pair, Hook, Level, Kick, Climb, Teeth, Drop, Bank, Dive, Mantle,
        Overlap, Reach, Dome, High, Twist, Vee, Stub, Swoop, Ear, Crest, Shade, Skim, Folded, Rounded, Last
    };
    // Articulated outline in local wing coordinates. Start at the tail of
    // the sweep, visit the peaks and return by the lower membrane. Bow is
    // a signed deflection normal to the chord. A rounded fold can remove
    // an exposed point completely without changing other parts of the span.
    struct Rib {double x,y,bow;};
    using StrokePath=std::array<Rib,10>;
    static const StrokePath& motion(Stroke k) {
        static constexpr StrokePath keys[]={
            {{{0,57,7},{13,28,0},{38,5,6},{68,1,6},{92,18,5},
              {100,52,5},{95,79,7},{76,96,1},{51,94,-5},{17,91,8}}},
            {{{0,80,6},{6,44,7},{24,12,8},{51,21,-1},{78,2,8},
              {100,33,8},{94,78,6},{70,98,-3},{51,89,-6},{23,93,0}}},
            {{{0,82,-7},{23,48,3},{28,5,-6},{56,30,-5},{95,3,6},
              {100,22,0},{81,69,-4},{63,69,-3},{41,100,2},{14,95,1}}},
            {{{0,54,-6},{25,26,-1},{41,3,-9},{63,19,-3},{74,6,-7},
              {100,43,-4},{92,78,-8},{65,82,-6},{53,100,-5},{30,89,-10}}},
            {{{0,16,-8},{25,28,-6},{44,6,-7},{68,23,-8},{85,0,-7},
              {100,66,-6},{75,74,-9},{50,100,-7},{36,76,-8},{12,82,-6}}},
            {{{0,61,-7},{24,32,-3},{40,0,-9},{62,27,-5},{80,5,-4},
              {100,16,1},{86,67,-8},{68,74,-6},{58,96,-5},{25,98,-11}}},
            {{{0,52,-7},{29,16,-7},{48,2,-9},{63,24,-10},{82,10,-12},
              {100,49,-10},{86,85,-8},{64,76,-8},{54,98,-10},{31,100,-11}}},
            {{{0,14,-9},{32,21,-6},{48,0,-12},{67,29,-8},{92,33,-6},
              {100,73,-9},{78,100,-9},{51,88,-7},{37,72,-6},{15,81,-11}}},
            {{{0,41,-6},{15,21,-5},{21,0,-13},{61,10,-9},{88,4,-13},
              {100,54,-12},{82,91,-10},{61,84,-11},{47,100,-10},{18,84,-11}}},
            {{{0,21,-6},{24,15,-7},{39,2,-12},{57,33,-9},{84,34,-11},
              {100,78,-9},{74,100,-6},{57,85,-8},{29,74,-10},{11,58,-8}}},
            {{{0,24,-12},{41,11,-8},{56,0,-7},{78,21,-9},{92,16,-11},
              {100,73,-7},{78,81,-6},{63,100,-8},{32,86,-9},{10,96,-8}}},
            {{{0,34,-6},{26,23,-7},{34,0,-6},{59,24,-12},{78,17,-6},
              {100,48,-10},{81,87,-9},{57,99,-7},{47,75,-11},{21,76,-6}}},
            {{{0,43,-4},{26,23,-4},{40,0,-7},{44,26,-2},{80,8,9},
              {100,37,2},{94,82,-9},{69,77,-9},{61,100,-7},{31,93,-10}}},
            {{{0,77,5},{11,46,5},{34,25,3},{63,1,8},{91,10,6},
              {100,56,5},{91,74,-4},{56,75,-6},{42,100,-8},{15,95,-6}}},
            {{{0,53,-6},{31,25,-5},{37,4,-13},{65,5,-6},{85,23,-11},
              {100,35,-14},{90,77,-11},{73,94,-9},{44,100,-13},{20,73,-11}}},
            {{{0,5,-13},{33,12,-8},{60,0,-12},{70,31,-8},{98,41,-12},
              {96,84,-13},{70,98,-12},{55,94,-13},{26,92,-10},{11,53,-9}}},
            {{{0,17,-6},{26,46,-4},{45,40,-2},{62,17,0},{79,4,-1},
              {100,38,4},{86,71,-4},{64,65,-7},{37,98,0},{21,70,-6}}},
            {{{0,24,-4},{15,9,-4},{32,20,-6},{56,3,-9},{77,28,-3},
              {100,56,1},{88,94,-6},{60,92,-5},{44,78,-8},{19,73,-7}}},
            {{{0,65,-9},{19,56,-4},{39,19,-6},{51,33,-8},{70,8,-4},
              {100,0,1},{92,63,-9},{80,89,-7},{53,82,-7},{38,100,-9}}},
            {{{0,24,-6},{22,32,-4},{50,8,-4},{58,22,-4},{78,3,-8},
              {100,55,-3},{88,86,-3},{60,83,-6},{49,100,-5},{23,82,-6}}},
            {{{0,30,1},{24,8,4},{43,0,3},{57,10,4},{80,7,7},
              {100,34,3},{96,80,-3},{73,69,-5},{61,99,-10},{30,66,-3}}},
            {{{6,37,1},{22,20,3},{36,6,2},{54,13,3},{70,13,1},
              {94,18,-5},{104,55,-8},{86,85,-6},{49,86,-3},{21,77,-2}}},
            {{{0,43,-7},{34.3,.8,-23.5},{65,-5.3,-6},{77,22,1},{96,42,2},
              {97,61,-8},{66,56,-6},{61,84,-13},{46,71,-1},{23,81,-7}}},
            {{{0,25,-6},{24,12,-5},{35,4,-8},{58,21,4},{88,4,7},
              {100,51,7},{96,91,3},{60,95,-5},{40,80,-5},{21,66,-6}}},
            {{{0,39,-2},{9,14,4},{30,8,6},{56,18,-3},{70,1,5},
              {100,42,5},{92,91,-3},{73,83,-5},{51,100,-7},{12,89,-6}}},
            {{{0,38,-1},{21,22,-2},{47,0,-6},{66,21,-5},{89,11,-6},
              {100,45,-6},{91,80,-6},{65,91,-3},{48,98,-2},{27,64,-5}}}
        };
        return keys[k];
    }
    struct Key {
        double x,y,w,h;
        Stroke stroke;
        double roll=0;
    };
    void shape(const Key& a,const Key& z,double t,Point pos) {
        Layer guard(c);shift(pos.x,pos.y);
        rotate(lerp(a.roll,z.roll,t));
        double w=lerp(a.w,z.w,t),h=lerp(a.h,z.h,t);
        scale(w*.01,h*.01);
        auto rib=[&](int i){
            auto f=motion(a.stroke)[i],g=motion(z.stroke)[i];
            return Rib{lerp(f.x,g.x,t)-50,lerp(f.y,g.y,t)-50,lerp(f.bow,g.bow,t)};
        };
        auto point=[&](int i){auto r=rib(i);return Point{r.x,r.y};};
        Point first=point(0);m(first);
        for(int i=0;i<10;++i) {
            Point u=point(i),v=point((i+1)%10);
            double sag=rib(i).bow;
            Point bend=normal(v-u)*(-sag*(sag>0?1.16:.89));
            b(mix(u,v,.33)+bend,mix(u,v,.66)+bend,v);
        }
        close();
        scale(100/w,100/h);
        fillEdge(flat?0x151515:0x120f27,std::clamp(h*.059,.56,1.46),
                 flat?0x151515:0x120f27);
    }
    void flight(double time,int first,std::initializer_list<Key> beats) {
        double k=time-first;
        if(k<0 || k>=double(beats.size()-1)) return;
        int i=int(k);double u=k-i;
        const Key* v=beats.begin()+i;
        auto axis=[&](double Key::*field) {
            auto key=[&](int j){return playphraseme::Key{double(j),v[j].*field};};
            double a=v[0].*field,b=v[1].*field;
            double l=i?tangent(key(-1),key(0),key(1)):b-a;
            double r=(i+2<int(beats.size()))?tangent(key(0),key(1),key(2)):b-a;
            return lerp(a,b,ease(u))+u*(1-u)*(l*(1-u)-r*u);
        };
        shape(*v,v[1],ease(u),{axis(&Key::x),axis(&Key::y)});
    }

    void draw() {
        const double t=cue.pose()-(cue.drawing>=742 ? 64 : 0);
        if (t<678 || t>=697) return;
        // High entries. A detached sliver above the first lump comes
        // back into it before the fork of the fine twig.
        flight(t,680,{{66,6,19,12,Closed,17},{92,16,26,13,Pair,10},{122,23,31,15,Stub,4},
            {143,33.5,33,24,Bank,17},{173,44,39,24,High,5},{207,53,37,29,Bank,18},
            {230,55,33,21,Mantle,-61},{262,56,37,15,Climb,-35},{301,51,47,16,Level,-7},
            {336,53,41,17,High},{374,59,36,15,Kick,11},{403,70,27,17,Closed,22},
            {435,81,31,16,Drop,8},{465,92,34,16,Level,8},{507,103,34,14,Level}});
        flight(t,681,{{96,3,19,6,Closed,10},{117,11,11,6,Closed,-24},{143,33,11,5,Stub}});
        flight(t,684,{{356,7,41,17,Drop,19},{382,19,39,21,Overlap,15},{405,31,44,21,Level,10},
            {442,44,42,23,Kick},{459,56,35,24,Bank},{484,68,34,16,Drop},{517,79,31,14,Level}});

        // Two adjacent silhouettes converge over the upper left arc.
        flight(t,678,{{63,146,6,5,Closed},{82,145,7,5,Closed,-12},{104,139,14,8,Dome,-21},
            {136,134,13,8,Hook},{162,126,18,10,Hook},{183,119,19,11,Hook},
            {219,118,19,13,Hook},{245,114,23,12,Hook},{273,108,29,17,Climb},
            {313,107,37,16,Swoop},{343,105,43,16,Closed},{387,110,39,18,Level,6},
            {416,112,39,15,Level,5},{454,122,26,16,Pair,30},{484,131,29,18,Drop,6},
            {518,142,29,18,Drop}});
        flight(t,678,{{74,147,15,9,Closed,-7},{96,146,20,10,Closed,-11},{121,141,24,15,Pair,-6},
            {146,136,31,15,Pair},{180,132,24,16,Teeth},{210,129,28,15,Pair,-8},
            {245,124,42,15,Level},{270,123,43,18,Teeth},{296,125,33,24,Bank},
            {327,128,38,23,Teeth},{362,134.3,46,21,Folded,4},{401,145,34,28,Drop},
            {424,150,47,21,Level,10},{456,167,24,22,Dive},{492,185,30,17,Drop},
            {529,201,29,17,Level}});
        flight(t,684,{{72,145,29,12,High},{104,144,37,16,Level},{133,139,39,18,Swoop},
            {177,133,43,18,Swoop},{225,123,40,22,Dome},{262,115,46,22,Teeth,-9},
            {298,104,42,18,Reach},{337,100,35,20,Dome},{378,102,38,19,Level},
            {423,108,41,21,Teeth},{462,118,34,16,Level},{502,123,33,15,Level},
            {540,130,28,14,Level}});

        // One descent brushes the ear. The later one masks both upper
        // lids for a single exposure. Paint the latter above the owl.
        flight(t,678,{{68,84,17,11,Closed,14},{86,96,18,14,Closed,41},{103,111,23,13,Rounded},
            {125,125,23,12,Rounded},{153,144,24,18,Overlap,13},{181,155,25,15,Drop},
            {214,164.5,37,16.8,Ear},{254.8,167.7,33,16.5,Crest},{285.2,168.7,35,21.6,Bank},
            {323,173,36,26,Overlap},{362,184,36,26,Dive},{391,196.8,32,28,Bank,18},
            {418,208,32,23,Dive,15},{450,218,29,26,Drop,16},{480,234,28,19,Drop},{510,249,26,20,Drop}});
        flight(t,682,{{69,84,23,15,Overlap},{95,106,27,17,Level,15},{117,124,30,19,Drop},
            {147,144,33,23,Drop,14},{171,156,32,22,Kick,16},{200,166,34,21,Kick,9},
            {240,171.5,41.5,16.7,Shade,1},{280,168.9,45,22,Skim,-5},{323,169,47,21,Reach},
            {372,166,40,18,Level},{416,169,35,16,Stub},{454,175,41,16,Level},
            {491,179,29,12,Level},{528,183,28,12,Level}});

        // The small scallop between the left lid and the pupil stays
        // attached to the crossing wing, then turns up on the right.
        if (t>687 && t<689) {
            double exposed=window(t,687,688,688,689);
            double x=track(t,{{687,191},{688,229.3},{689,268}});
            double y=track(t,{{687,167},{688,172},{689,167}});
            band({x-1,y-3},{x+3,y},{x+1.6,y+3*exposed},{x+.9,y+7.3*exposed},
                 2.5,2.34,1.85,1.1);
            fill(flat?0x151515:0x120f27);
        }

        // Each dark-on-dark crossing uses the same projection, including
        // the exposures where a shape is only legible on one side of a gap.
        flight(t,679,{{56,193,16,13,Closed,8},{74,207,24,15,Rounded},{95,221,24,18,Rounded},
            {127,236,34,15,Stub},{165,252,26,15,Overlap,9},{205,264,37,17,Kick},
            {239,269,35,15,Kick},{277,275,35,17,Overlap},{306,278,34,18,Bank},
            {334,286,34,21,Mantle,5},{363,295,34,19,Bank},{391,300,42,24,Level},
            {416,309,32,22,Overlap},{445,318,32,19,Mantle},{468,326,33,16,Climb},
            {497,333,31,16,Level},{525,339,29,15,Level}});
        flight(t,681,{{36,228,23,14,Dome},{68,229,33,15,Dome,-6},{108,230,29,13,Closed,-3},
            {143,228,41,19,Climb},{183,224,38,21,Level,-7},{221,220,33,20,Level},
            {263,228,32,20,Closed},{302,230,34,19,Climb},{332,245,31,30,Bank,28},
            {368,256,34,28,Twist,18},{403,265,30,22,Stub},{439,278,33,17,Drop},
            {465,280,35,17,Climb},{502,284,36,16,Level},{539,287,35,14,Level}});
        flight(t,685,{{71,205,30,18,Kick,18},{96,221,27,26,Twist,14},{125,236,38,23,Kick,12},
            {162,246,34,17,Rounded},{197,262,35,19,Kick},{236,281,36,19,Level},
            {277,290,35,18,Level},{315,294,36,19,Closed},{351,292,32,15,Stub},
            {391,299,40,14,Overlap},{441,309,43,19,Climb,7},{488,319.4,31,14.7,Last},
            {531,331,30,14,Level}});
        flight(t,685,{{68,285,39,14,Level,-8},{106,276,39,15,Climb},{141,267,37,19,Swoop},
            {179,264,38,20,Teeth},{219,258,33,18,Climb,-16},{265,245,35,18,Level},
            {312,242,35,18,Mantle},{347,247,34,19,Kick,-7},{382,252,36,20,Overlap},
            {423,259,35,14,Mantle},{468,268,35,16,Level},{515,275,33,15,Level}});

        // Below the perch only the upper lobe may still be in frame.
        flight(t,678,{{67,309,17,11,Drop},{89,323,19,13,Closed},{115,332,19,18,Stub},
            {138,346,25,15,Closed},{170,357,28,14,Pair},{205,361,29,14,Pair},
            {240,364,32,14,Pair},{272,366,29,13,Closed},{305,371,30,13,Closed}});
        flight(t,682,{{158,342,27,12,Mantle},{186,349,22,11,Vee},{222,356,27,16,Closed},
            {256,354,29,12,Stub},{293,350,37,18,Level},{323,351,33,18,Teeth},
            {358,356,34,18,Bank},{396,363,32,17,Teeth},{432,372,30,16,Level}});
    }
};

} // namespace playphraseme::gust
