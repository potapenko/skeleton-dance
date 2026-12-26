#pragma once
#include "cropped-path.hpp"
#include "rib-shadow.hpp"
#include "../../films/skeleton-dance/windows/w29/book.hpp"
#include "../../films/skeleton-dance/windows/w29/handoff.hpp"

namespace runhome {
struct HeldChest : Handoff {
    using Handoff::Handoff;
    void stack(const Lines& body){
        relief::ribShadow(*this,7588,[](Point p){return p;},outline());
        Handoff::stack(body);
    }
};

// An exact half-step has two equally close outlines. For a head
// returning from outside the picture, approach from the side with
// both temples visible. Reverse the neighbouring controls as well,
// so the midpoint and the derivative of the trajectory are the same.
struct Pages {
    const Book& score;
    int between=-1;
    int paper(int n)const{return between<0?n:2*between+1-n;}
    const Pose& pose(int n)const{return score.pose(paper(n));}
    const Exposure& exposure(int n)const{return score.exposure(paper(n));}
};
} // namespace runhome
#define Book Pages
#include "../../films/skeleton-dance/windows/w29/motion.hpp"
#undef Book

namespace runhome {
class Passing {
    using Aperture=playphraseme::relief::CroppedPath;
    Pages pages;
    Gesture body;
    Aperture frame;
    Pose combined;
    bool exposed=false,entering=false;
    // On the two returns the near shoulder runs into the far wrist
    // on the same stroke. On the last lift the two long toe ends
    // are indexed with that farther figure. Choose the pair as one
    // drawing, including its ink and interior openings.
    static bool leftPair(const Curve& line){
        return line.owner==1 || line.owner==2;
    }
    Point project(Point p)const{
        Point q=body.point(p);
        return exposed?frame.expose(p,q+shift())-shift():q;
    }
    void receive(const Book& score,Cue cue){
        Pages reverse{score,cue.drawing};
        Gesture arrival(reverse,cue);
        if(cue.phase()!=.5 || length2(arrival.shift()-body.shift())>1.e-8 ||
           length2(arrival.lights().at(0)-body.lights().at(0))>1.e-8 ||
           length2(arrival.lights().at(1)-body.lights().at(1))>1.e-8)
            throw std::runtime_error("Unregistered turn at the left edge");
        // Keep a single surface per performer. A stretched half-socket
        // or a partial replacement of the jaw changes the expression.
        combined=body.key();
        auto join=[&](Lines& visible,const Lines& next){
            visible.erase(std::remove_if(visible.begin(),visible.end(),leftPair),visible.end());
            for(auto& line:visible)for(auto& p:line.knots)p=project(p);
            for(const auto& line:next)if(leftPair(line)){
                auto& copy=visible.emplace_back(line);
                for(auto& p:copy.knots)p=arrival.point(p);
            }
        };
        join(combined.ink,arrival.key().ink);
        join(combined.bone,arrival.key().bone);
    }
public:
    Passing(const Book& book,Cue cue):pages{book},body(pages,cue){
        int n=cue.drawing;
        if(!cue.step || book.pose(n).key==book.pose(n+1).key)return;
        bool crossing=n>=7341 && n<7392;
        bool leap=n>=7581 && n<7587;
        if(!crossing && !leap)return;
        exposed=true;
        entering=cue.phase()==.5 && (n==7375 || n==7383 || n==7390);
        for(const auto& curve:body.key().bone){
            auto& path=curve.knots;
            if(leap)frame.observe(path,Aperture::Top,.18,2.,10.);
            if(!crossing || (entering && leftPair(curve)))continue;
            if(curve.owner==1)frame.observe(path,Aperture::Left,.18,2.,12.);
            if(curve.owner==4){
                frame.observe(path,Aperture::Right,.18,2.,12.);
                // The right profile is closed on the last complete
                // sample of the scan, inside the antialiased rim.
                if(body.key().key==7371 || body.key().key==7373)
                    frame.observe(path,Aperture::Right,1.35,4.5,8.);
            }
            if(curve.owner==1 || curve.owner==4)
                frame.observe(path,Aperture::Bottom,.18,2.,10.);
        }
        if(entering)receive(book,cue);
    }
    const Pose& key()const{return entering?combined:body.key();}
    Point shift()const{return body.shift();}
    const std::vector<Point>& lights()const{return body.lights();}
    Point point(Point p)const{return entering?p:project(p);}
};
} // namespace runhome
#define Gesture Passing
#define Handoff HeldChest
#include "../../films/skeleton-dance/windows/w29/program.hpp"
#undef Handoff
#undef Gesture
