#pragma once
#include "choreography.hpp"
#define PLAYPHRASEME_EMBED
#include "../../units/lawn/program.hpp"
#undef PLAYPHRASEME_EMBED

namespace assignment {

// Internal views for checking the independent background and the drawing
// before illumination. The single-argument production player always prints.
enum class View { print, set, monochrome, bones };

class Solo : public Brush {
    const Action& action;
    const Body& actor;
    bool plain;
    Color pen;
    std::vector<Loop> paths,depth,recess;

    void trace() { trace(paths); }
    void trace(const std::vector<Loop>& loops) {
        for (const auto& path:loops) {
            size_t count=path.size();
            m(path.front());
            for(size_t i=0;i<count;++i) {
                Point a=path[(i+count-1)%count],p=path[i],q=path[(i+1)%count],z=path[(i+2)%count];
                auto handle=[](Point u,Point v) {
                    double d=length(u),e=length(v);
                    if(d*e<.000001)return Point{0,0};
                    // Preserve the tooth corners. Longer contour spans
                    // take the tangent of both incident chords.
                    double k=range(dot2(u,v)/(d*e),-.44,.56);
                    return (u*(1./d)+v*(1./e))*(k*.174*std::min(d*1.43,e));
                };
                b(p+handle(p-a,q-p),q-handle(z-q,q-p),q);
            }
            close();
        }
    }
    void impact() {
        // These marks live on the lawn. An in-between can already
        // use the next outline before the crown hits the ground.
        if(action.exposure<2557||action.exposure>2559)return;
        if(action.exposure==2557) {
            lineTo({194,297.7},{196.4,297.1},1.3,pen,.75);
            lineTo({199,296.8},{201,296.9},1.18,pen,.72);
            lineTo({270.4,294.8},{271.9,294.5},1.24,pen,.78);
            lineTo({276.3,294.7},{279,295.6},1.26,pen,.72);
            lineTo({224.8,308.7},{223.7,311.2},1.74,pen);
            lineTo({222.5,315.5},{221.2,318.2},1.65,pen);
            lineTo({256,307.7},{257.7,310.2},1.78,pen);
            lineTo({259.5,314.3},{261.1,316.4},1.53,pen);
        } else if(action.exposure==2558) {
            lineTo({170,303.7},{177.1,300.3},1.54,pen,.87);
            lineTo({181.5,300.8},{187.1,298.2},1.45,pen,.82);
            lineTo({285.7,296.6},{290.6,296.5},1.52,pen,.73);
            lineTo({298.3,296.2},{303.8,295.4},1.5,pen,.79);
            lineTo({221.7,322.3},{217.6,328},1.73,pen);
            lineTo({216.6,332.6},{214.7,336.9},1.8,pen);
            lineTo({265.5,323.2},{268.3,328.3},1.78,pen);
            lineTo({269.9,332.3},{273.2,337.4},1.76,pen);
        } else {
            lineTo({146.8,309.8},{157.5,307.5},1.52,pen,.73);
            lineTo({160.5,304.6},{164.9,303.2},1.2,pen,.55);
            lineTo({307.6,299.4},{311.8,299.8},1.13,pen,.58);
            lineTo({313.9,300.1},{322.8,301.6},1.64,pen,.79);
            lineTo({211.5,344.6},{209.6,349.2},1.7,pen);
            lineTo({208.9,352.7},{206.3,358.1},1.58,pen,.8);
            lineTo({274.1,340.8},{274.9,344.5},1.59,pen,.93);
            lineTo({279.1,349.4},{279.6,351.4},1.32,pen,.79);
        }
    }
    void contactInk() {
        if(action.key==2557||action.key==2558) {
            // Two dark, narrow stretches remain continuous as the
            // far arm tilts out from the cage. The break is at the elbow.
            Articulation elbow(action);
            auto arm=[&](double x,double y){return elbow.carry({x,y},-1);};
            if(action.key==2557) {
                Point a=arm(271.45,224.2),p=arm(271.1,228.6);
                Point q=arm(270.75,231.7),z=arm(270.25,235.4);
                m(a);b(p,q,z);stroke(2.8,pen);
                m(a);b(p,q,z);stroke(.85,plain?0x676767:0x766275);
            } else {
                Point a=arm(280.5,249.3),p=arm(278.6,252.3);
                Point q=arm(274.1,258.5),z=arm(269.65,262.8);
                m(a);b(p,q,z);stroke(3.75,pen);
                m(a);b(p,q,z);stroke(1.25,plain?0x898989:0x9b8873);
            }
        }
        if(action.key==2565) {
            // Back the entire orbit, including the corner cut by the
            // diagonal bone. Let the foreground overlap hide this ink.
            Layer keep(c);
            Point eye=actor[dome];
            cairo_rectangle(c,eye.x-24,eye.y-6,22,22);
            clip();
            trace(depth);stroke(1.9,pen);
        }
    }
    void mouthBack() {
        if(action.key!=2603 && action.key!=2605 && action.key!=2607)return;
        // The forward opening admits the background. The narrow
        // return under the cheek is dark behind the last tooth.
        Layer keep(c);
        Point drift=actor[dome]-action.base.joints[dome];
        shift(drift.x,drift.y);
        if(action.key==2603) {
            move(136,170);
            curve(141,170.5,143.5,175,144.1,179.8);
            line(137,181);
            close();fill(pen);
            return;
        }
        if(action.key==2605) {
            move(155.8,154);
            curve(162.6,154.8,165,155.4,166.1,162.6);
            curve(166.4,165.7,163.8,167.3,157.2,168.2);
            close();fill(pen);
            return;
        }
        move(175,144.8);
        curve(182.4,145,185.4,145.8,186.1,151.1);
        curve(186.5,155,188,158,185.7,160.3);
        line(175.9,160.2);
        close();fill(pen);
        // A dim sliver remains at the far end of the upper row.
        move(181.2,147.8);
        curve(181.8,146.8,183.3,147,183.7,148.4);
        curve(184.1,150.5,181.3,150.5,181.2,147.8);
        close();fill(plain?0x919191:0xc0ac8f);
    }
    void ivory() {
        // The same upright light field follows the skull on either side
        // of the moving lawn. A single mask admits the stone and rail
        // through the gaps between the teeth, ribs and fingers.
        const Point head=actor[dome];
        Gradient body(0,head.y-28,0,329);
        body.at(0,0xfff0ce);
        body.at(.29,0xf5e1bf);
        body.at(.65,0xead4b0);
        body.at(.9,0xddc99f);
        body.at(1,0xb5b5b7);
        trace();fill(body);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        trace();fill(white);
        auto coverage=cairo_pop_group(c);

        Gradient cranium(head.x-9,head.y-13,61);
        cranium.at(0,0xfffce6);
        cranium.at(.55,0xffedc1,.87);
        cranium.at(.79,0xefceab,.44);
        cranium.at(1,0xb3afac,0.);
        cairo_set_source(c,cranium.p);
        cairo_mask(c,coverage);
        innerLight(coverage,{-.72,-1.1},0x68678b,.89);
        cairo_pattern_destroy(coverage);

        // The darker toe lies behind the contact edge. Keep its own
        // tonal study inside the original two contours at every turn.
        if(!recess.empty()) {
            Layer keep(c);
            trace();clip();
            Gradient shade(0,300,0,319);
            shade.at(0.,0xb1a08b);
            shade.at(.55,0xc2ad90);
            shade.at(1.,0xa89788);
            trace(recess);fill(shade);
        }
        if(action.key==2756) {
            // The end of the upturned foot exposes two horizontal toes.
            // The lower one takes the ground light. Carry its gradient
            // with the toe as the ankle starts rolling off the grass.
            Layer tread(c);
            trace();clip();
            Articulation turn(action);
            auto point=[&](double x,double y){return turn.carry({x,y},-1);};
            Point far=point(354.7,310.2),near=point(354.7,314.6);
            Gradient pad(far.x,far.y,near.x,near.y);
            pad.at(0,0xddc99f,0);
            pad.at(.48,0xefd9b1,.53);
            pad.at(1,0xffefc7,.83);
            m(point(343.8,306.3));l(point(364.7,306.3));
            l(point(365.2,316.5));l(point(343.8,316.5));
            close();fill(pad);
        }
    }
public:
    Solo(cairo_t* context,const Action& a,bool unlit)
        :Brush(context),action(a),actor(a.body),plain(unlit),pen(plain?0x171717:0x0a0820) {
        Articulation bend(action);
        for(const auto& path:action.base.ink)depth.push_back(bend.animate(path));
        for(const auto& path:action.base.shadow)recess.push_back(bend.animate(path));
        paths.reserve(action.base.contours.size());
        for(auto& path:action.base.contours)paths.push_back(bend.animate(path));
    }
    void draw() {
        Layer keep(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        impact();
        contactInk();
        // Internal ink islands on the skull are opaque. The spaces around
        // the ribs, the folded knees and the open hands show the real set.
        trace(depth);fill(pen);
        mouthBack();
        Point face=mix(actor[dome],actor[chin],.5);
        for(const auto& path:paths) {
            double area=0;
            Point centre{};
            for(size_t i=0;i<path.size();++i) {
                Point a=path[i],b=path[(i+1)%path.size()];
                centre=centre+a;
                area+=a.x*b.y-a.y*b.x;
            }
            if(area>0 && length(centre*(1./path.size())-face)<29) {
                m(path[0]);for(size_t j=1;j<path.size();++j)l(path[j]);
                close();fill(pen);
            }
        }
        trace();
        stroke(plain?2.46:2.63,pen);
        if(plain){trace();fill(0xd3d3d3);}
        else ivory();
    }
};

class Player {
    Score score;
    Sheet frame;
    panorama::Stage background;
    View view;
public:
    explicit Player(int height,View v=View::print)
        :frame(height*61/45,height),view(v) {}
    Sheet& draw(const Cue& cue) {
        if(cue.drawing<firstDrawing||cue.drawing>=afterDrawing)
            throw std::out_of_range("w11 picture is outside its window");
        Action pose(score,cue);
        Layer keep(frame.ctx);
        Brush brush(frame.ctx);
        brush.scale(frame.height/360.,frame.height/360.);
        bool mono=view==View::monochrome;
        if(view==View::bones||mono)brush.paint(mono?0x686868:0x423761);
        else background.paint(frame.ctx,cue);
        if(view!=View::set)Solo(frame.ctx,pose,mono).draw();
        frame.check();
        return frame;
    }
};
} // namespace assignment
