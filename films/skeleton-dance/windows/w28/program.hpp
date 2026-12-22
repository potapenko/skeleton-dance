#pragma once

#define PLAYPHRASEME_EMBED
#include "../../units/percussion/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "dawn.hpp"
#include "light.hpp"

namespace playphraseme::w28 {
using namespace playphraseme;
enum View { print, unlit, leadOnly, partnerOnly, setOnly };

class Scene {
    Book book;
    percussion::Stage stage;
    Sheet output;
    std::unique_ptr<Sheet> sunrise;
    View view;
    void enamel(const Gesture& action,Material kind){
        Brush pencil(output.ctx);
        if(view==print){
            const bool lower=kind==partner;
            // Centre the two pools on the photographed cranium, including
            // the pupil-free profile and its rotation during the throw.
            const Pose& paper=action.pose();
            Point pivot=lower ? paper.second[2].p : paper.lead[6].p+Point{-3.,3.};
            Light(pencil.c).ivory(output,action.move(pivot,kind),lower,action);
            return;
        }
        pencil.color(0x161616);
        cairo_set_line_width(pencil.c,3.0);
        cairo_stroke_preserve(pencil.c);
        pencil.color(0xdadada);
        cairo_set_line_width(pencil.c,.32);
        cairo_stroke_preserve(pencil.c);
        pencil.fill(0xdadada);
    }
    void drawActor(const Gesture& action,Material kind,Material shadow){
        Brush pencil(output.ctx);
        drawPaths(pencil.c,action,shadow);
        pencil.fillEdge(view==print ? outline : 0x161616,.6,view==print ? outline : 0x161616);
        drawPaths(pencil.c,action,kind);
        enamel(action,kind);
    }
    void uncoverThigh(const Gesture& action,const Cue& cue){
        // The two hanging feet cross the thigh on successive drawings.
        // During the clearances the uncovered length runs between the
        // visible hip and knee on 7074, 7076 and 7077. Lay it behind
        // both sets of ends. Neither camera anchor is overpainted.
        if(cue.step!=1||(cue.drawing!=7075&&cue.drawing!=7076))return;
        const bool first=cue.drawing==7075;
        const Point start=action.move(first?Point{172.,220.}:Point{163.,205.},player);
        const Point end=action.move(first?Point{212.,253.}:Point{191.,227.},player);
        const double angle=std::atan2(end.y-start.y,end.x-start.x);
        auto ctx=output.ctx;
        constexpr double pi=3.141592653589793;
        cairo_new_path(ctx);
        cairo_arc(ctx,start.x,start.y,3.2,angle+.5*pi,angle+1.5*pi);
        cairo_arc(ctx,end.x,end.y,2.95,angle-.5*pi,angle+.5*pi);
        cairo_close_path(ctx);
        enamel(action,player);
    }
    void drawBird(const Gesture& action){
        Brush pencil(output.ctx);
        drawPaths(pencil.c,action,body);
        if(view==print)Light(pencil.c).feathers();
        else pencil.fillEdge(0x141414,.48,0x141414);
        for(auto kind:{feet,shaft,comb,face}){
            drawPaths(pencil.c,action,kind);
            if(view==print){
                Light field(pencil.c);
                auto centre=action.move(action.pose().lead[kind==comb?0:1].p,kind);
                if(kind==comb)field.bladeOfComb(centre);
                else field.flesh(kind,centre);
                continue;
            }
            pencil.color(0x141414);
            cairo_set_line_width(pencil.c,kind==feet ? 2.35:3.0);
            cairo_stroke_preserve(pencil.c);
            pencil.fill(0xdcdcdc);
        }
        auto eye=action.gaze();
        if(eye.size()==4){
            auto aperture=[&](){
                auto at=eye[0].p,r=eye[1].p;
                pencil.oval(at.x,at.y,r.x,r.y,eye[0].radius/rad);
            };
            aperture();
            pencil.fillEdge(view==print ? 0xfff3d0:0xdedede,1.25,outline);
            Layer within(output.ctx);
            aperture();
            pencil.clip();
            auto at=eye[2].p,r=eye[3].p;
            pencil.oval(at.x,at.y,r.x,r.y,eye[2].radius/rad);
            pencil.fill(view==print ? 0x0d0a20:0x171717);
        }
    }
public:
    explicit Scene(int height,View v=print):output(height*61/45,height),view(v){
        cairo_scale(output.ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& cue){
        const int n=cue.drawing;
        const bool cut=n==7116||n==7236;
        const Gesture action(book[n],book[cut?n:n+1],cut?0.:cue.phase());
        auto ctx=output.ctx;
        Layer save(ctx);
        Brush pencil(ctx);
        if(view==print||view==setOnly){
            if(n<7117)stage.paint(ctx,cue);
            else {
                if(!sunrise){
                    sunrise=std::make_unique<Sheet>(output.width,output.height);
                    cairo_scale(sunrise->ctx,output.width/488.,output.height/360.);
                    Horizon::sky(*sunrise);
                    Fence(sunrise->ctx).landscape(book[7117]);
                }
                output.copy(*sunrise);
            }
        }else pencil.paint(0x898989);
        if(view!=setOnly){
            if(n<7117){
                if(view==print)Light(ctx).floor(action,n,true,true);
                if(view!=partnerOnly)uncoverThigh(action,cue);
                if(view!=leadOnly)drawActor(action,partner,hollows);
                if(view!=partnerOnly){
                    if(n>=7093)drawActor(Gesture(book[7097],book[7097],0.),player,sockets);
                    else drawActor(action,player,sockets);
                    // Dotted trails have an exposure, not an interpolated
                    // location half-way between the two sticks.
                    drawPaths(ctx,Gesture(book[n],book[n],0),accent);
                    pencil.fill(0x151322);
                }
            }else drawBird(action);
        }
        output.check();
        return output;
    }
};
} // namespace playphraseme::w28

namespace assignment {using Player=playphraseme::w28::Scene;}
