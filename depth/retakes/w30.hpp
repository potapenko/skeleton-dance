#pragma once
#include "clock.hpp"
#include "cropped-path.hpp"
#include "rib-shadow.hpp"
#include "../../films/skeleton-dance/windows/w30/profiles.hpp"
#include "../../films/skeleton-dance/windows/w30/stride.hpp"
#include "../../films/skeleton-dance/windows/w30/title.hpp"

#define PLAYPHRASEME_EMBED
#include "../../films/skeleton-dance/units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED

namespace procession {
// A fixed streak of light on the lower root becomes visible behind
// the descending hands. The previous window holds the same roll.
// Introduce the two parts only under opaque moving ink. The first
// hand covers x136–150 at the half turn. The second covers the
// end through x155 on the following turn. No part travels with them.
struct LastMorning : Stage {
    void paint(cairo_t* c,const Cue& cue)const{
        Stage::paint(c,cue);
        if(cue.pose()<7592.5)return;
        Layer local(c);
        Brush root(c);
        if(cue.pose()<7594.5){
            cairo_rectangle(c,135.,227.,15.,19.);
            root.clip();
        }
        root.shift(136.2,234.85);root.rotate(15.85);
        Gradient sheen(0.,-1.55,0.,1.55);
        constexpr Color soft=0xc2ddc1;
        sheen.at(0,soft,0.);sheen.at(.2,soft,.25);
        sheen.at(.47,soft,.67);sheen.at(.74,soft,.38);sheen.at(1.,soft,0.);
        root.band({0.,0.},{6.1,.3},{12.5,-.22},{19.2,0.},.04,2.16,2.03,.02);
        root.fill(sheen);
    }
};
} // namespace procession

namespace lastbone {
using namespace playphraseme;

// In the measured book a bright sliver of root or marble can share
// the level of ivory. The real surfaces already live behind the actor.
// The other omitted paths are the disconnected sections of the long
// digits restored as continuous strokes below.
inline bool detached(int pose,std::size_t ring){
    auto listed=[=](std::initializer_list<unsigned> indices){
        return std::find(indices.begin(),indices.end(),ring)!=indices.end();
    };
    // These indices belong to the checksum-verified contour book.
    // A horizontal band can share a boundary with an upright digit.
    // Follow its contact with the real rising board on either side.
    switch(pose){
        case 7593:return listed({1,2,8,9,11,15,18,22,23,27,29,30,31});
        case 7595:return listed({7,14,15,16,18,19,20});
        case 7597:return listed({4,7,8,9,10,21,26});
        case 7599:return listed({3,4,5,8,9,13,21,23,24,26,31,38});
        case 7601:return listed({10,11,12,13,31,36,43,45,46,48,51,55});
        // At the lift, the rectangle between the upright fingers
        // is the face of the distant marker. The small triangular
        // gaps below it expose the cover.
        case 7603:return listed({5,6,12,15,16,17,38,39,48,49,53,55,57,58,60,61,62});
        case 7605:return listed({2,5,12,13,15,39,40});
        // The long line behind the elbows belongs to the rear
        // lip. The short rectangle by the near tip is on the root.
        case 7607:return listed({10,11,12,13,14,21,26,30,33,34,35,38,39,40});
        case 7609:return listed({7,10,11,12,13});
        case 17767:return ring==1;
        default:return false;
    }
}

struct FallingInk : Bone {
    using Bone::Bone;
    void survey(int pose,const Gradient& ivory,double width,double border){
        if(pose==7593 || pose==7595 || pose==7597){
            cairo_new_path(c);
            return;
        }
        lit(ivory,width,border);
    }

    template<class Place>
    void strands(int pose,Place place){
        Gradient ivory(92,215,147,338);
        ivory.at(0,0xfff3ce);ivory.at(.59,0xffedc6);ivory.at(1,0xdfc9a5);
        // Use the five joints of the falling body. The upper fan
        // turns behind the knee. The two long ends below it pass
        // in front of the far rim but behind the near lip.
        auto line=[&](Point a,Point u,Point v,Point z,double width,double rim=.97){
            m(place(a));b(place(u),place(v),place(z));lit(ivory,width,rim);
        };
        switch(pose){
            case 7593:
                line({154.5,220.1},{154.3,228.7},{154.7,236.9},{154.9,245.9},1.59);
                line({157.6,218.8},{157.9,229.4},{157.4,240.6},{157.6,248.3},1.92);
                line({160.5,221.4},{161.1,231.2},{160.1,245.3},{161.,253.4},1.51);
                line({155.6,265.7},{154.1,269.8},{154.6,274.6},{153.5,278.7},1.32);
                line({159.6,258.5},{158.7,266.3},{157.3,273.7},{156.,280.6},1.85);
                line({162.6,253.1},{162.,261.2},{161.2,272.5},{159.1,279.2},1.55);
                line({156.1,281.3},{156.5,282.7},{157.4,283.9},{158.,283.4},2.62);
                line({160.9,285.7},{159.,294.7},{157.7,307.1},{156.5,315.4},2.03,1.24);
                line({163.6,284.4},{164.,294.6},{161.9,310.5},{158.,320.2},1.95,1.23);
                break;
            case 7595:
                line({158.4,293.8},{159.6,300.7},{159.3,312.9},{160.9,319.4},2.9,1.13);
                line({175.4,255.7},{177.2,265.4},{175.9,274.1},{175.4,281.},1.09,.92);
                line({169.8,299.7},{169.6,306.1},{168.8,311.7},{168.4,317.5},1.51);
                line({172.5,296.2},{172.,302.8},{171.8,310.6},{171.,316.1},1.35);
                line({174.3,294.2},{175.2,300.5},{174.9,307.3},{173.8,312.},1.16);
                break;
            case 7597:
                line({174.2,295.2},{173.8,301.5},{174.7,310.2},{174.,315.5},1.49);
                line({175.4,283.6},{178.5,292.7},{178.7,303.5},{178.4,314.3},1.88);
                line({178.,285.6},{182.7,290.3},{181.3,306.3},{182.5,318.4},1.95);
                line({180.6,321.2},{180.3,324.6},{180.,326.3},{180.3,329.8},1.3);
                line({183.8,317.5},{183.3,321.6},{183.8,325.2},{183.8,329.8},1.92);
                line({186.,321.6},{187.5,323.4},{187.2,326.3},{187.3,329.3},1.51);
                break;
            case 7599:
                line({174.7,305.1},{176.1,311.1},{176.8,322.6},{177.5,327.9},1.53);
                line({178.,302.4},{179.1,308.1},{179.3,319.7},{179.9,324.4},1.37);
                line({181.9,302.8},{183.7,308.8},{182.7,320.3},{182.7,327.7},2.08);
                line({179.3,331.3},{180.7,331.},{181.7,331.3},{182.6,331.8},1.31,1.1);
                break;
            case 7601:
                // The shortest tip reappears left of the two brighter
                // ones. The moving front edge hides the rest of it.
                line({175.4,331.1},{175.2,331.8},{175.5,332.9},{175.7,333.5},1.37,1.05);
                break;
            case 7603:
                line({148.9,315.4},{145.7,319.8},{142.3,324.8},{137.8,330.2},1.41);
                line({152.7,315.6},{148.5,320.6},{144.9,326.9},{141.2,331.6},1.53);
                line({156.,316.3},{153.4,321.4},{147.4,328.7},{144.5,333.},2.03);
                break;
            case 7607:
                // The rightmost shaft on each side crosses the
                // shadow below the cover in one unbroken stroke.
                line({141.8,221.9},{143.3,227.1},{144.7,235.1},{144.8,240.9},1.83,.91);
                line({145.7,221.3},{147.4,226.8},{147.7,235.8},{148.4,242.6},1.79,.98);
                line({170.9,221.6},{174.9,227.5},{176.6,236.4},{177.7,244.9},1.74,.95);
                break;
            case 7609:
                // The outside edge is visible in deep penumbra
                // before it returns to the light on the final tilt.
                m(place({140.9,261.7}));
                b(place({141.4,266.6}),place({141.1,271.5}),place({142.,276.7}));
                color(inkColour());cairo_set_line_width(c,3.18);cairo_stroke_preserve(c);
                stroke(1.41,flat?0x656565:0x726355);
                break;
            case 7611:
                line({143.1,304.2},{143.2,305.4},{143.2,306.7},{143.1,308.2},1.46,.93);
                break;
        }
    }
    template<class Place>
    void finish(int pose,Place place,const Gradient& ivory,double border,double rim){
        paintBone(ivory,border,rim);
        // The return is behind the diagonal, but continuous where its
        // light joins the two exposed tips. Only this interior segment
        // crosses the pen borders of the separate ivory shapes.
        if(pose==7595){
            m(place({133.1,292.5}));
            b(place({135.3,292.4}),place({138.7,291.96}),place({141.4,291.48}));
            if(flat)stroke(1.82,0xe4e4e4);
            else lineWash(ivory,1.82);
            m(place({158.8,297.6}));
            b(place({159.6,303.6}),place({159.2,311.8}),place({160.5,317.7}));
            if(flat)stroke(2.51,0xe4e4e4);
            else lineWash(ivory,2.51);
        }
    }
};

// The supporting tips exchange which drawing defines their
// outline halfway through the drop. Keep their height relative to
// the cover continuous through that switch. At 7607 a sliver of the
// field shows above the fingers. It closes on the next downward beat.
template<class Place>
inline Point alongCover(const Cue& cue,int pose,Place move,Point p){
    Point q=move(p);
    const int n=cue.drawing;
    if(!cue.step || (n!=7606 && n!=7608 && n!=7610))return q;
    constexpr Point left[]={{138.8,187.6},{141.8,221.1},{144.6,261.9},{146.6,304.1}};
    constexpr Point right[]={{165.4,179.6},{166.1,220.6},{174.1,261.7},{174.4,304.}};
    auto arc=p.x<157.?left:right;
    int j=(n-7606)/2;
    Point toe=arc[j+(pose>n)];
    double rise=lerp(arc[j].y,arc[j+1].y,cue.phase())-move(toe).y;
    double reach=pose==7611?21.6:pose==7609?15.:25.;
    q.y+=rise*(1.-range(p.y-toe.y,pose==7611?5.5:1.2,reach));
    return q;
}

struct Descent : Drawings {
    using Drawings::trace;
    template<class Position>
    void fallingPaths(const Cue& cue,FallingInk& pen,int id,Position position)const{
        auto move=[&](Point p){return alongCover(cue,id,position,p);};
        relief::ribShadow(pen,id,move,pen.inkColour());
        if((id>=7593 && id<=7611) || id==17767){
            pen.strands(id,move);
            // Apply the same tangent and wrapping as the signed book.
            // Keep each entire counter with its surrounding shape.
            const auto& paths=(*this)[id];
            Ring path;
            for(std::size_t j=0;j<paths.size();++j){
                if(detached(id,j))continue;
                path.clear();
                const auto& ink=paths[j];
                // One loop contains both the bent elbow and the
                // bright board behind it. Between the two crossings
                // continue down the outside of the elbow itself.
                for(std::size_t k=0;k<ink.size();++k){
                    if(id==7599 && j==34 && k>=12 && k<=23)continue;
                    path.push_back(move(ink[k]));
                }
                auto n=path.size();
                auto outgoing=handle(path.back(),path[0],path[1]);
                pen.m(path[0]);
                for(std::size_t i=0;i<n;++i){
                    Point q=path[(i+1)%n];
                    auto next=handle(path[i],q,path[(i+2)%n]);
                    pen.b(path[i]+outgoing,q-next,q);
                    outgoing=next;
                }
                pen.close();
            }
            return;
        }
        if(id!=7588 && id!=7589 && id!=7591){
            Drawings::trace(pen,id,move);
            return;
        }
        relief::CroppedPath frame;
        for(const auto& path:(*this)[id])
            frame.observe(path,relief::CroppedPath::Top,.13,1.8,id==7588?17.:38.);
        Drawings::trace(pen,id,[&](Point p){return frame.expose(p,move(p));});
    }
};
} // namespace lastbone

// Scope the extra ink strictly to the falling and returning silhouettes.
#define Drawings Descent
#define Bone FallingInk
#define trace(...) fallingPaths(cue,__VA_ARGS__)
#define lit(...) survey(key.drawing,__VA_ARGS__)
#define paintBone(...) finish(key.drawing+shift,place,__VA_ARGS__)
#include "../../films/skeleton-dance/windows/w30/tumble.hpp"
#undef paintBone
#undef lit
#undef trace
#define Stage LastMorning
#include "../../films/skeleton-dance/windows/w30/program.hpp"
#undef Stage
#undef Bone
#undef Drawings
