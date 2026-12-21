#pragma once
#include "performance.hpp"

namespace dare {
struct Secondary : Pen {
    const Score& data;
    const Cue& cue;
    const cats::Style& style;
    Secondary(cairo_t* context,const Score& d,const Cue& t,const cats::Style& s)
        :Pen(context),data(d),cue(t),style(s){}

    void branch(){
        // The fork has its own cycle, including one repeated drawing
        // while the cats move. Do not borrow the later pilot's phase.
        auto at=[&](int k)->const Gust& {
            return data.wind[((k==1790?1789:k)-1590)%16];
        };
        auto& a=at(cue.drawing);
        auto& z=at(cue.drawing+1);
        const double t=cue.phase();
        auto bend=[&](auto p,const auto& q,double width){
            for(std::size_t j=0;j<p.size();++j)p[j]=mix(p[j],q[j],t);
            strokeThrough(p,width,0x15112d);
            return p.back();
        };
        auto leaf=[&](Point p,double tilt,double rx=8.,double ry=3.65){
            oval(p.x,p.y,rx,ry,tilt);fill(0x130e2b);
        };
        band({27,49},{39,44},{57,40},{66,44},3.3,3.,2.,1.2);fill(0x130f2c);
        bend(a.stem,z.stem,1.75);
        leaf(bend(a.high,z.high,1.46),-9.);
        leaf(bend(a.low,z.low,1.28),8.);
        if(a.bud.x>0){
            leaf(mix(a.bud,z.bud.x?z.bud:a.bud,t),-27,6.8,3.2);
            leaf(mix(a.mate,z.mate.x?z.mate:a.mate,t),9,6.35,3.1);
        }
        auto n=[&](int j){return lerp(a.overhead[j],z.overhead[j],t);};
        for(int j:{0,3}){
            move(n(j),-2);curve(n(j)+24,n(j+2)*1.15,n(j+1)-9,n(j+2)+4,n(j+1)+18,-3);
            stroke(1.4,0x120f2d);
            leaf({n(j+1),n(j+2)},21.,7.8,3.5);
        }
        for(int j=0;j<6;++j){
            double u=j/5.,x=lerp(n(6),n(8),u);
            double y=j==4?n(9)-8:n(9)*u*u-3.2*(5-j);
            move(x-14,-4);line(x,y);stroke(1.6,0x15102d);
            leaf({x,y},42.-u*72.,4.85,8.15);
        }
    }

    void hiss(){
        int k=cue.drawing;
        bool again=k>=1726;
        int beat=k-(again?1726:1662);
        if(beat<0||beat>=int(data.spray.size()))return;
        // The jets start at the mouths, cross above the cap and fan out
        // in front of the middle stone. Keep each photographed glint.
        const double u=cue.phase();
        for(const Drop& d:data.spray[beat]){
            Point v{std::cos(rad*d.angle),std::sin(rad*d.angle)};
            if(beat<4 && (d.p.x>235)==(v.x>0))v=v*(-1);
            if(beat>=4 && v.y<0)v=v*(-1);
            const double reach=std::min(9.,d.length*.54);
            const Point centre=d.p+v*(reach*u)+Point{0.,(beat-3)*.54*u+u*u};
            auto strength=again?d.second:d.first;
            const double a=d.length*.5,b=std::clamp(d.length*.24,1.48,2.62);
            oval(centre.x,centre.y,a,b,d.angle);fill(cats::pen,.94);
            oval(centre.x,centre.y-.22,a*.71,b*.49,d.angle);
            fill(style.flat?white:0xffefcc,.26+.74*strength);
        }
    }

    void impact(){
        int k=cue.drawing-1846;
        if(k<0||k>=4)return;
        const auto& now=data.bursts[k];
        const auto& then=data.bursts[k+1];
        const double u=cue.phase();
        for(std::size_t j=0;j<now.stars.size();++j){
            auto shape=now.stars[j];
            if(shape.empty())continue;
            auto& target=then.stars[j];
            if(target.size()==shape.size()){
                for(std::size_t i=0;i<shape.size();++i)shape[i]=mix(shape[i],target[i],u);
            }else{
                // The lower point vanishes into the grass. Continue along
                // its last tangent only while the drawing is still visible.
                const auto& before=data.bursts[k-1].stars[j];
                for(std::size_t i=0;i<shape.size();++i)shape[i]=shape[i]+(shape[i]-before[i])*u;
            }
            loop(shape,.36);
            if(style.flat)fill(0x111111);
            else if(shape.front().y>273.)fill(0x0a0920);
            else{
                Gradient g(shape[0].x,shape[0].y,shape[5].x,shape[5].y);
                g.at(0,0x241934);g.at(1,0x0c0b23);
                fillEdge(g,.52,0x171028);
            }
        }
        for(auto [a,b]:now.strokes){
            auto delta=(b-a)*(.52*u);
            // Carry the wake along the moving star through the exit.
            // The dashes separate from each other as the spray expands.
            if(k==3&&a.x>215.){
                const bool east=a.y>125.;
                const auto& point=now.stars[east?2:1][0];
                const auto& target=then.stars[east?2:1][0];
                delta=east?(target-point)*u:Point{30.,-13.}*u;
            }
            // The last short streaks lose density as they leave the
            // centre. Preserve their direction and the space between them.
            if(k>=2&&a.x>185.){
                auto head=a+delta,end=b+delta;
                band(head,mix(head,end,.35),mix(head,end,.8),end,.18,.83,.69,.21);
                fill(cats::pen,k==3?.63:.80);
            }else lineTo(a+delta,b+delta,1.22,cats::pen,.86);
        }
    }
};
} // namespace dare
