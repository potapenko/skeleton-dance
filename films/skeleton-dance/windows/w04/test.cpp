// Focused scene checks. The editorial measurements test the encoded movie.
#include "program.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace wood;

void require(bool condition,const char* message) {
    if(!condition)throw std::runtime_error(message);
}
int difference(Sheet& a,Sheet& b,int l,int t,int r,int bottom) {
    int count=0,z=a.height/360;
    auto p=a.data(),q=b.data();
    for(int y=t*z;y<bottom*z;y++)
        for(int i=4*(y*a.width+l*z);i<4*(y*a.width+r*z);i++)
            if(p[i]!=q[i])++count;
    return count;
}
int value(Sheet& s,int x,int y){
    int z=s.height/360;
    auto p=s.data();
    int sum=0;
    for(int i=0;i<z;++i)for(int j=0;j<z;++j){
        int off=4*((y*z+i)*s.width+x*z+j);
        sum+=(p[off]+6*p[off+1]+3*p[off+2])/10;
    }
    return sum/(z*z);
}
int openings(Sheet& s,int x,int top,int bottom,int threshold){
    int count=0;
    bool open=false;
    for(int y=top;y<bottom;y++){
        bool light=value(s,x,y)>=threshold;
        count+=light&&!open;
        open=light;
    }
    return count;
}

void contact() {
    Player player(1080);
    for(int i:{865,1057}){
        int span=i==865?2:3;
        for(int j=0;j<span;++j){
            auto& f=player.draw({0,i,j,span,false});
            // Follow the hand up. At y=74 the sky below the hand
            // starts to enter the old crop on the first in-between.
            int bottom=77-int(8.*j/span);
            require(openings(f,222,49,bottom,40)==2,"Count both slots in the upper hand");
            for(int y=280;y<=297;++y)
                require(value(f,249,y)<26,"A new rim of light cuts across the perch");
            int left=0,right=0;
            for(int y=297;y<=314;++y){
                for(int x=242;x<=246;++x)left+=value(f,x,y)>23 && value(f,x,y)<80;
                for(int x=256;x<=262;++x)right+=value(f,x,y)>23 && value(f,x,y)<80;
            }
            require(left && right,"Two folds must remain on the lower ends");
        }
    }
    for(int i:{867,1047,1051,1055,1059}){
        int steps=i==867?2:3;
        int previous=0;
        for(int j=0;j<=steps;++j){
            bool closed=j==steps;
            auto& f=player.draw({0,i+closed,closed?0:j,steps,false});
            if(j==0 || closed){
                int count=openings(f,225,57,81,70);
                require(count==(closed?3:2),"Lost a seam in the folding branch");
                require(value(f,239,78)<45,"Extra hole beneath the palm");
            }
            // The glimmer between outer joints lengthens into a bent
            // slot. Both exposure lengths must carry the same sweep.
            int area=0;
            for(int y=81;y<=100;++y){
                int left=235,right=257;
                while(left<right && value(f,left,y)>85)++left;
                while(left<right && value(f,right,y)>85)--right;
                for(int x=left+1;x<right;++x)area+=value(f,x,y)>85;
            }
            require(area>previous,"The outer slot stopped opening or disappeared");
            previous=area;
        }
    }
}

void phaseAndLight() {
    Options calm;
    calm.paint.dynamics=false;
    Player still(720,calm),live(720);
    for(int i=865;i<1158;++i) {
        Cue key{0,i,0,2,i==1157};
        auto& a=still.draw(key);
        auto& b=live.draw(key);
        require(!difference(a,b,0,0,488,360),"Inertia moved an exposure");
    }
    for(int i:{865,993,1040,1048}) {
        Cue between{0,i,1,2,false};
        auto& a=still.draw(between);
        auto& b=live.draw(between);
        require(difference(a,b,269,182,327,258)>20,"Feathers lost their lag");
        require(!difference(a,b,0,180,164,350),"The trunk moved with the feathers");
        require(!difference(a,b,218,295,299,327),"Foot contact moved with the feathers");
    }
    Sheet held(976,720);
    held.copy(live.draw({0,966,0,2,false}));
    auto& next=live.draw({0,967,1,3,false});
    require(!difference(held,next,170,130,315,328),"The forward pose must hold");
    require(difference(held,next,122,0,454,75)>100,"The twig must move during the hold");
    held.copy(live.draw({2895,1157,0,3,true}));
    auto& last=live.draw({2897,1157,2,3,true});
    require(!difference(held,last,0,0,488,360),"The last drawing leaked into the cut");
}

void coldStart(){
    // Carry the same photographed view through a real 24-frame restart.
    Sheet before(2928,2160);
    {
        Player live(2160);
        live.draw({2259,902,2,3,false});
        live.draw({2260,903,0,2,false});
        before.copy(live.draw({2261,903,1,2,false}));
    }
    Player fresh(2160);
    auto& at=fresh.draw({2261,903,1,2,false});
    require(!difference(before,at,0,0,488,360),"A cold start changed the held wash");
}

void isolation(){
    Options none;
    none.paint.bird=false;none.reach=false;none.twigs=false;
    Player background(720,none);
    none.paint.bird=true;
    Player bird(720,none);
    none.paint.bird=false;none.reach=true;
    Player branch(720,none);
    Cue key{0,1039,0,3,false};
    auto& plate=background.draw(key);
    auto& owl=bird.draw(key);
    auto& hand=branch.draw(key);
    require(difference(plate,owl,181,124,350,325)>10000,"Missing owl");
    require(!difference(plate,hand,220,208,316,325),"The bird leaked into the branch");
    require(difference(plate,hand,50,0,331,202)>10000,"Missing reaching limb");
    require(!difference(plate,owl,0,0,398,102),"The reaching limb leaked into the bird");
    require(!difference(plate,owl,97,273,203,344),"The perch belongs to the set");
}
} // namespace

int main()try{
    contact();
    phaseAndLight();
    isolation();
    coldStart();
    std::cout<<"Checked contact, finger openings, exposure anchors, inertia, holds, cut, layer isolation and cold start.\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
