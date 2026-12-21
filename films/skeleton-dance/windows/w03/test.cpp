// Build with c++ -std=c++17 -O2 test.cpp $(pkg-config --cflags --libs cairo)
// Run from the film workspace with the normal one-job media reservation.
#include "program.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using namespace playphraseme;
using Image=std::vector<unsigned char>;
constexpr int scale=2;
constexpr int height=360*scale;
constexpr int width=488*scale;

Image copy(Sheet& sheet) {
    auto bytes=sheet.data();
    return Image(bytes,bytes+height*width*4);
}
double difference(const Image& left,const Image& right,int x0,int y0,int x1,int y1) {
    double delta=0;
    for(int y=y0*scale;y<y1*scale;++y)
        for(int x=x0*scale;x<x1*scale;++x)
            for(int c=0;c<3;++c){
                int i=(y*width+x)*4+c;
                delta+=std::abs(int(left[i])-int(right[i]));
            }
    return delta/((x1-x0)*(y1-y0)*scale*scale*3.);
}
void require(bool ok,const char* issue) {
    if (!ok) throw std::runtime_error(issue);
}

void turn() {
    owl::Scene incoming(height);
    gust::Layers locked;
    locked.light.dynamics=false;
    gust::Scene active(height), rigid(height,locked);
    Image previous=copy(incoming.draw(1603-owl::firstSlot));
    Image shared=copy(incoming.draw({1604,641,0,3,false}));
    for(int frame=1604;frame<=1607;++frame){
        Cue key=frame==1607 ? Cue{frame,642,0,2,false} : Cue{frame,641,frame-1604,3,false};
        Image current=copy(active.draw(key));
        Image still=copy(rigid.draw(key));
        // Keep the exact two marks under the wood. A test only at the
        // first exposure missed a different foot shape on the first step.
        require(difference(previous,current,210,293,287,325)==0,"Grip or creases moved");
        require(difference(previous,current,187,266,346,330)<.3,"Step at seat");
        require(difference(previous,current,123,0,414,69)>.05,"Twig stopped");
        if(frame==1604) {
            require(difference(current,shared,0,0,488,360)<.001,"Different opening lighting");
            require(difference(current,previous,181,147,310,330)<.001,"Broken shared pose");
        } else {
            require(difference(current,previous,217,153,280,202)>2,"Delayed head turn");
            require(difference(current,previous,190,175,216,261)<9,"Left shoulder jump");
            require(difference(current,previous,278,176,304,261)<8,"Right shoulder jump");
        }
        if(key.step) {
            require(difference(current,still,195,190,219,255)>0,"No left vane response");
            require(difference(current,still,279,185,300,261)>0,"No right vane response");
        } else require(current==still,"Inertia displaced an anchor");
        previous=std::move(current);
    }
}

void gustOnset() {
    gust::Scene player(height);
    Image hold=copy(player.draw({1617,646,0,2,false}));
    Image last=copy(player.draw({1694,677,0,3,false}));
    require(difference(hold,last,189,145,322,328)==0,"Movement inside the held pose");
    for(int step=1;step<=3;++step){
        Cue cue=step==3 ? Cue{1697,678,0,2,false} : Cue{1694+step,677,step,3,false};
        auto current=copy(player.draw(cue));
        double delta=difference(last,current,210,294,288,326);
        require(delta>0 && delta<(step==1?3.:7.5),"Jump or stall at first release");
        require(difference(hold,current,235,285,253,298)<.1,"Grip above free ends moved");
        last=std::move(current);
    }
}

void layers() {
    gust::Layers setup;
    setup.light.flat=true;
    auto image=[](gust::Layers view, Cue time){
        gust::Scene actor(height,view);
        return copy(actor.draw(time));
    };
    const Cue crossing{1722,688,0,2,false};
    const Cue rake{2115,845,0,2,false};
    const Cue above{2037,814,0,3,false};
    auto full=image(setup,crossing);
    auto without=setup;
    without.bats=false;
    auto clear=image(without,crossing);
    require(difference(full,clear,226,167,263,180)>16,"Bat failed to mask the upper lids");
    require(difference(full,clear,226,184,263,199)==0,"Bat covered the lower cheek");
    require(difference(full,clear,316,90,383,147)>12,"High flight lost a wing");
    // A gap in the hand must reveal the same light as the actor-free set.
    auto curl=image(setup,above);
    auto bare=setup;
    bare.light.bird=false;
    bare.arm=false;
    bare.bats=false;
    auto moon=image(bare,above);
    require(difference(curl,moon,214,107,231,120)==0,"Moon hidden behind finger gap");
    require(difference(curl,moon,218,188,273,227)>100,"Owl is missing");
    auto head=image(setup,rake);
    without=setup;
    without.arm=false;
    auto noHand=image(without,rake);
    require(difference(head,noHand,204,126,316,189)>12,"Rake did not reach the crown");
    require(difference(head,noHand,225,200,287,310)==0,"Arm displaced the support");
}

void closingKnuckles() {
    // A bright pinhole can occupy less than one camera pixel. Check the
    // projected joint at delivery resolution, including both in-betweens.
    constexpr int density=6;
    gust::Scene player(360*density);
    for(int i=0;i<3;++i) {
        for(int step=0;step<3;++step) {
            auto& frame=player.draw({2142+i*10+step,856+i*4,step,3,false});
            const auto* image=frame.data();
            auto light=[&](int left,int top,int right,int bottom) {
                int n=0;
                for(int y=top*density;y<bottom*density;++y)
                    for(int x=left*density;x<right*density;++x)
                        if(image[(frame.width*y+x)*4+1]>84)++n;
                return n;
            };
            require(!light(238,69,243,74),"Light behind the releasing knuckle");
            if(step==0) {
                require(light(219,59,232,64)>35,"Lost the high crease");
                require(light(236,81,246,101)>900,"Lost the long outer opening");
            }
            require(light(216,66,231,82)>120,"Closed the inner finger gaps");
        }
    }
}

void returns() {
    gust::Scene stage(height);
    auto draw=[&](int n,int drawing,int interval=3,int step=0){
        return copy(stage.draw({n,drawing,step,interval,false}));
    };
    auto rest=draw(1617,646,2);
    auto gust=draw(1704,681);
    auto gust2=draw(1707,682,2);
    require(difference(gust,gust2,280,176,322,258)>5,"Collapsed alternating fringe");
    require(difference(gust,draw(1864,745),190,145,320,328)==0,"Missing wind return");
    require(difference(rest,draw(1774,709),190,145,320,328)==0,"Frontal stance did not return");
    auto step=draw(1705,681,3,1);
    draw(2162,864);
    require(step==draw(1705,681,3,1),"Restart changed a moving drawing");
    auto closed=draw(2142,856);
    require(closed==draw(2152,860) && closed==draw(2162,864),"Finger cycle slipped");
    auto opened=draw(2145,857,2);
    require(difference(closed,opened,154,52,262,124)>5,"Fingers never opened");
    auto tall=draw(2122,848);
    require(difference(tall,closed,216,152,267,198)>18,"Missing upward glance");
}
}

int main() try {
    turn();
    gustOnset();
    layers();
    returns();
    closingKnuckles();
    std::cout<<"Owl continuity, grip, inertia, occlusion, returns and restarts passed.\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
