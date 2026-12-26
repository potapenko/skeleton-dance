#pragma once
#include "clock.hpp"
#include "cropped-path.hpp"
#include "rib-shadow.hpp"
#include "shared-step.hpp"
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
        case 7589:return listed({21,22,25,27,29});
        case 7591:return listed({22,30,41,42,70,72});
        case 7593:return listed({1,2,8,9,11,15,18,22,23,27,29,30,31,44,47,48,49,52,63,64,65,83});
        case 7595:return listed({7,14,15,16,18,19,20,35,36,38,39,40,41,46,53,56,58});
        case 7597:return listed({4,7,8,9,10,21,26,29,31,32,44,47,48,57,66,67});
        case 7599:return listed({3,4,5,8,9,13,21,23,24,26,31,38,39,43,48,49,53,57,58,59,60});
        case 7601:return listed({10,11,12,13,31,36,43,45,46,48,51,54,55,61,67,77});
        // At the lift, the rectangle between the upright fingers
        // is the face of the distant marker. The small triangular
        // gaps below it expose the cover.
        case 7603:return listed({5,6,12,15,16,17,38,39,48,49,55,57,58,60,61,62});
        // The thin slivers on the inside of the folded limb follow
        // the open field. The small ivory ends under them have pen
        // margins and belong to the descending figure.
        case 7605:return listed({2,5,12,13,15,18,21,30,39,40});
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
        if((pose>=7589 && pose<=7597) || pose==7605){
            cairo_new_path(c);
            return;
        }
        lit(ivory,width,border);
    }

    // Read the two hands separately. The free ends pass behind the
    // wrist on the following row. A dim foreshortened end may finish
    // well before the two fingers in front of it.
    template<class Place>
    void freeEnds(int pose,Place place,const Gradient& ivory){
        auto finger=[&](Point a,Point u,Point v,Point z,double width,bool far=false){
            m(place(a));b(place(u),place(v),place(z));
            if(!far){lit(ivory,width,.96);return;}
            color(inkColour());cairo_set_line_width(c,width+1.65);
            cairo_stroke_preserve(c);
            stroke(width,flat?0xbcbcbc:0xd4c3a7);
        };
        switch(pose){
            case 7589:
                // A faint third turn below each of the two brighter pairs.
                finger({214.8,46.1},{219.6,49.8},{225.2,53.4},{231.,54.1},1.08,true);
                finger({189.3,96.4},{191.3,102.7},{196.4,109.5},{201.9,112.1},1.21,true);
                // The marker shows through the wrist. Its silhouette had
                // cut the moving fingers at the same two heights.
                finger({139.6,179.7},{142.2,169.8},{144.,159.8},{146.4,152.4},1.49);
                finger({142.8,181.3},{146.1,171.},{147.7,161.},{149.3,151.},1.82);
                finger({145.9,182.9},{150.1,173.2},{152.,160.},{152.1,152.8},1.88);
                break;
            case 7591:
                // One vertical is visible above the crossing arm and the
                // shortest of the other three ends lies against the bark.
                finger({206.3,16.3},{205.3,22.8},{205.,29.2},{204.8,37.3},2.62);
                finger({114.1,156.3},{113.5,162.1},{113.8,169.8},{113.5,174.5},1.11,true);
                finger({179.1,119.6},{180.3,125.1},{184.,130.6},{188.4,133.},1.31,true);
                finger({180.3,117.6},{184.9,125.6},{190.2,132.7},{195.8,135.6},1.8);
                finger({182.2,117.3},{189.9,124.6},{195.8,132.9},{200.9,135.9},1.98);
                finger({141.7,216.6},{142.6,209.5},{141.8,201.6},{142.7,196.1},1.32,true);
                finger({144.4,217.},{146.,209.3},{144.3,200.6},{146.,193.8},1.63);
                finger({147.9,217.},{150.5,210.9},{151.9,201.8},{149.8,194.8},1.67);
                break;
            case 7593:
                // Two narrow separations cross the upper aperture.
                // Continue the three oblique strokes beyond the crop.
                finger({187.,24.4},{189.3,23.3},{190.9,23.7},{193.8,21.},1.27,true);
                finger({186.4,16.4},{190.8,11.9},{196.8,8.6},{201.9,5.2},1.59,true);
                finger({205.7,2.6},{204.1,4.1},{205.4,5.3},{207.1,7.1},1.61,true);
                finger({210.1,5.2},{213.1,2.3},{217.8,-.4},{221.1,-2.1},2.78);
                finger({210.9,8.4},{218.6,4.4},{224.8,1.7},{231.4,-1.5},1.97);
                finger({211.2,10.6},{223.,7.7},{231.2,2.4},{233.9,.55},1.85);
                finger({184.8,87.7},{191.1,90.4},{199.2,94.1},{206.9,92.7},1.5,true);
                finger({185.1,84.7},{194.,86.3},{202.,88.8},{209.9,88.},2.74);
                finger({186.2,82.5},{195.6,84.9},{203.2,82.8},{210.3,83.3},1.74);
                finger({181.2,146.7},{189.2,153.6},{197.4,161.},{203.7,159.6},1.57,true);
                finger({181.3,145.2},{191.2,151.7},{200.6,157.5},{206.7,157.8},1.57);
                finger({181.6,142.4},{190.7,148.2},{203.,151.8},{208.7,155.9},2.93);
                finger({148.8,131.4},{149.1,137.5},{150.1,142.9},{151.,146.6},1.53,true);
                finger({151.4,131.3},{152.3,138.5},{153.4,147.7},{154.6,152.6},1.54);
                break;
            case 7595:
                finger({182.3,178.8},{190.3,185.5},{198.3,191.3},{203.1,192.5},1.55,true);
                finger({182.1,176.8},{192.7,182.6},{201.3,188.6},{206.4,190.9},1.53);
                finger({183.3,174.5},{192.8,179.7},{201.6,182.6},{208.8,187.8},2.48);
                // The leftmost shaft passes under the near forearm.
                finger({149.1,165.2},{151.5,173.2},{153.6,177.1},{156.,182.2},1.26,true);
                finger({153.8,165.2},{157.1,174.4},{161.5,183.7},{163.7,191.1},1.71);
                finger({157.8,164.1},{159.4,170.2},{162.4,176.9},{162.9,180.3},1.14,true);
                break;
            case 7597:
                // On the far upright only the lower part of the left
                // edge catches light. The other two extend above it.
                finger({148.4,86.3},{149.,79.8},{151.3,71.7},{152.8,66.9},1.35,true);
                finger({151.8,86.6},{153.4,78.5},{155.5,69.6},{157.5,62.5},1.61);
                finger({154.9,86.2},{157.3,77.3},{159.9,68.5},{162.1,61.9},1.75);
                finger({186.4,147.3},{189.2,147.8},{193.2,148.3},{197.,147.4},1.15,true);
                finger({177.3,144.1},{187.5,145.3},{196.8,146.2},{203.3,142.8},1.63);
                // The lower pair turns later and remains visible over
                // open turf. The brighter diagonal covers their roots.
                finger({186.7,207.6},{191.7,212.6},{196.5,216.8},{202.,219.1},1.0,true);
                finger({187.,205.6},{197.1,213.8},{207.4,221.3},{212.5,219.4},1.76);
                finger({187.4,202.9},{199.,210.3},{209.7,215.},{214.8,215.9},2.53);
                break;
            case 7599:
                finger({181.1,151.6},{188.,151.8},{197.5,149.5},{203.5,146.4},1.65);
                break;
            case 7601:
                finger({141.3,140.8},{141.,133.7},{144.4,118.9},{146.1,114.7},1.42);
                break;
        }
    }

    template<class Place>
    void strands(int pose,Place place){
        Gradient ivory(92,215,147,338);
        ivory.at(0,0xfff3ce);ivory.at(.59,0xffedc6);ivory.at(1,0xdfc9a5);
        freeEnds(pose,place,ivory);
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
            case 7605:
                // The three surveyed curves in tumble.hpp must use the
                // wrist placement too, including the reverse half-step.
                line({157,300},{159,313},{163,320},{171,325},1.77,1.18);
                line({160,301},{161,311},{167,319},{173,324},1.59,1.18);
                line({162,300},{165,310},{170,318},{175,323},1.4,1.18);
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

// When the exposed hand curls towards the sole, the spine continues
// to fall much faster than the fingertips. On the following beat the
// free tips overtake it. Each row records a high end and the centre
// of the side-facing fingers on the corresponding exposure.
template<class Place>
inline Point turningHand(const Cue& cue,int pose,Place move,Point p){
    Point q=alongCover(cue,pose,move,p);
    if(!cue.step || pose>7605)return q;
    if(cue.drawing==7594 && pose==7593){
        // The tips turn around the ankle while they leave the very
        // top. Do not translate the cropped end down a second time.
        double turn=range(p.x,205.,219.)*(1.-range(p.y,0.,12.));
        q.y-=turn*(q.y-p.y);
        q.x-=turn*range(p.x,211.,237.)*28.*cue.phase();
        return q;
    }
    int n=cue.drawing;
    if(n<7598 || n>7604 || n%2 || p.x<115.)return q;
    struct ReachMark {Point top,side;};
    constexpr ReachMark reach[]={
        {{181.,52.},{191.,145.}},{{176.,68.},{191.,154.}},
        {{165.,106.},{184.,204.}},{{165.,141.5},{177.,253.}},
        {{165.,180.},{163.,317.}}
    };
    int j=(n-7598)/2;
    const auto& from=reach[j];
    const auto& to=reach[j+1];
    const auto& mark=reach[j+(pose>n)];
    auto shift=[&](Point a,Point b){return mix(a,b,cue.phase())-(pose>n?b:a);};
    Point travel=mix(shift(from.top,to.top),shift(from.side,to.side),
                     range(p.y,mark.top.y+14.,mark.side.y-17.));
    double side=range(p.x,n==7604?124.:115.,mark.side.x-15.);
    // On 7602 the lid reaches the wrist. Keep the original joint
    // and crossing. Only the two exposed ends rotate down from it.
    if(n==7602){
        double curl=range(p.x,164.,194.)*range(p.y,185.,197.);
        side=lerp(side,curl,range(p.y,122.,161.));
    }
    double weight=side*(1.-range(p.y,mark.side.y+9.,mark.side.y+57.));
    return mix(q,p+travel,weight);
}

// At the first release the body drops while the far foot still
// rises. Its bend is at (276,24) on the common drawing and (241,23)
// at the next exposure. The crossing joint below follows the shorter
// turn towards the three tips visible on 7589.
inline Point releasingStep(Point p,Point body,double phase){
    if(!phase || p.x<217. || p.y>56.)return body;
    auto pivot=[&](Point from,Point to,double angle){
        Point v=p-from;
        double c=std::cos(phase*angle),s=std::sin(phase*angle);
        return mix(from,to,phase)+Point{c*v.x-s*v.y,s*v.x+c*v.y};
    };
    Point ankle=pivot({227.6,30.5},{211.2,34.4},-.51);
    Point q=mix(body,ankle,range(p.x,217.,227.)*range(p.y,11.,29.));
    Point bend=pivot({276.,24.},{241.,23.},-.53*range(p.x,274.,297.));
    double high=range(p.x,228.,260.)*(1.-range(p.y,29.,34.));
    return mix(q,bend,high);
}

struct Descent : Drawings {
    using Drawings::trace;
    template<class Position>
    void fallingPaths(const Cue& cue,FallingInk& pen,int id,Position position)const{
        auto move=[&](Point p){
            Point q=turningHand(cue,id,position,p);
            return id==7588?releasingStep(p,q,cue.phase()):q;
        };
        relief::ribShadow(pen,id,move,pen.inkColour());
        relief::StepPaths held;
        if(id==7588){held=(*this)[id];relief::sharedStep(held);}
        const auto& paths=id==7588?held:(*this)[id];
        relief::CroppedPath frame;
        if(id==7588 || id==7589 || id==7591)
            for(const auto& path:paths)
                frame.observe(path,relief::CroppedPath::Top,.13,1.8,id==7588?17.:38.);
        if((id>=7588 && id<=7611) || id==17767){
            auto inside=[&](Point p){return frame.expose(p,move(p));};
            if(id!=7588)pen.strands(id,inside);
            // Apply the same tangent and wrapping as the signed book.
            // Keep each entire counter with its surrounding shape.
            Ring path;
            for(std::size_t j=0;j<paths.size();++j){
                if(paths[j].empty() || detached(id,j))continue;
                path.clear();
                const auto& ink=paths[j];
                for(std::size_t k=0;k<ink.size();++k){
                    // The loop shares the outer elbow with the board.
                    // Continue down the arm between the two crossings.
                    if(id==7599 && j==34 && k>=12 && k<=23)continue;
                    // The thin far finger and the middle one start on
                    // the same illuminated palm. Follow the inner edge
                    // of the near finger down to the crossing forearm.
                    if(id==7593 && j==51 && k>=8 && k<=21){
                        if(k==8){
                            constexpr Point edge[]={{148.2,132.2},{150.,132.3},
                                    {153.5,132.1},{154.6,138.4},{156.8,153.6}};
                            for(Point p:edge)path.push_back(move(p));
                        }
                        continue;
                    }
                    // Keep the knuckle at the root of the three separate
                    // fingers. The old middle strand ended at the stone.
                    if(id==7595 && j==42 && k>=4 && k<=17)continue;
                    // The old exclusion for the rail also took the bottom
                    // of this curved lobe. Keep the contour continuous
                    // between the two surviving ends of the pelvic edge.
                    if(id==7595 && j==63 && k==52){
                        constexpr Point lobe[]={{127.5,127.7},{126.5,130.2},{121.4,133.8},
                                {118.5,136.8},{117.4,140.2},{118.6,143.4},
                                {122.1,146.1},{126.6,146.9},{128.,145.1},
                                {129.6,143.9},{129.5,137.3}};
                        for(Point p:lobe)path.push_back(move(p));
                    }
                    if(id==7595 && j==63 && k>=52 && k<=53)continue;
                    // At the lift the next wrist enters the
                    // same area from below. Keep its original joints
                    // and the reach of its three tips under the lip.
                    const bool lower=(id==7601 && j<=42)
                            || (id==7603 && (j<=27 || j==34))
                            || (id==7605 && j<=25 && j!=10);
                    path.push_back(lower?position(ink[k]):inside(ink[k]));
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
