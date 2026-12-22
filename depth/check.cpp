#include "camera.hpp"
#include <cstring>
#include <iostream>
#include <set>

namespace {
using namespace playphraseme;
using namespace playphraseme::relief;
void expect(bool result,const char* message){
    if(!result)throw std::runtime_error(message);
}
void checkTime(){
    std::set<int> ids;
    for(int i=0;i<7936;++i){
        const auto& item=shot(i);
        expect(item.first<=i&&*item.subject&&*item.contact&&*item.distance,"Missing scene reading");
        ids.insert(int(item.view));
    }
    expect(ids.size()==31&&shots.back().first==7807,"Missing an edit");
    for(int i:{0,416,417,427,448,449,481,483,511,516,560,2518,2530,2542,2553,3013,
               3068,3197,3260,3333,3354,3396,3525,3652,5389,5892,6697,7116,7117,7236,7807,7935})
        expect(parallax({0,i,0,2,true}).travel==0,"Drifting protected exposure");
    auto at=[](int i,double x){return parallax({0,i,0,2,false},{x,12.});};
    expect(shot(2207).view==View::Cats&&shot(2208).view==View::Visitor,
           "Changed action at the lift");
    expect(at(2207,0).travel>2.8&&at(2208,0).travel==2.85,
           "Reset at the visitor's entrance");
    auto a=at(4333,-1230.1875),b=at(4500,-1230.1875);
    expect(a.travel==b.travel&&a.travel==0,"Moving the set during the ring");
    expect(at(5121,-6269.75).travel==at(5133,-6269.75).travel,"Hold drift");
    expect(at(7587,-789.4375).travel==at(7806,-789.4375).travel,"Movement under the iris");
    auto stop=at(2757,1350.),step=at(2758,1331.76);
    expect(step.offset(.33)==0&&stop.offset(.33)==0&&step.travel<stop.travel,
           "Reversal or contact detached from the lawn");
    auto p=at(7503,1020),q=at(7526,390),r=at(7560,-114);
    expect(p.travel>q.travel&&q.travel>r.travel,"Run home changed direction at the paper seam");
    for(int i=3125;i<3145;++i)expect(at(i,0).travel==0,"Drift while hidden");
    for(int i=3481;i<3485;++i)expect(at(i,0).travel==0,"Drift after the fifth bounce");
    expect(at(6045,572).travel==at(6047,572).travel,"Camera moved on the open jaw hold");
    for(auto hold:std::array<std::pair<int,int>,8>{{
            {900,906},{934,938},{966,990},{1019,1029},{1462,1471},
            {1870,1922},{5929,5930},{6087,6088}}}){
        for(int i=hold.first;i<=hold.second;++i)
            expect(at(i,0).travel==at(hold.first,0).travel,"Camera creep on a protected pause");
    }
    auto check=parallax({3002,1199,1,2,false});
    expect(check.offset(.06)<-4.2&&check.offset(.59)<-1.8&&check.offset(1.)==0,
           "Midnight lens no longer matches the approved study");
    expect(parallax({2898,1158,0,2,false}).travel==0&&
           parallax({3107,1241,1,2,false}).travel==0,"Camera jump at an end of the study");
}
void checkPlanes(){
    Stack plates(1,{0x9a92ab,.18,.85,.17});
    plates.support("first-bed",.19);
    auto shape=[](Sheet& page){
        Brush ink(page.ctx);
        cairo_rectangle(page.ctx,120,40,40,180);ink.fill(0xa5babe);
    };
    plates.add({"stone",Material::stone,.5,Relation::planted,"first-bed"},
               {110,35,177,232},.2,shape);
    plates.add({"remote-trees",Material::foliage,.9},{10,30,280,233},.8,[](Sheet& page){
        Brush ink(page.ctx);
        cairo_rectangle(page.ctx,89,45,120,160);ink.fill(0x302958);
    });
    expect(plates.at("stone").object.distance==.19&&plates.at("remote-trees").blur>.45,
           "Lost contact or distant diffusion");
    auto expose=[&](Sheet& p,double travel){
        Brush b(p.ctx);b.paint(0xa5a5a5);
        plates.expose(p.ctx,{travel,.19});
        b.lineTo({28,144.5},{390,144.5},1.,0x080808);
        p.check();
    };
    Sheet start(488,360),moving(488,360),back(488,360);
    expose(start,0);expose(moving,4.);expose(back,0);
    auto a=start.data(),b=moving.data();
    expect(!std::memcmp(a,back.data(),488*360*4),"Playback history entered the set");
    expect(std::memcmp(a,b,488*360*4)!=0,"No depth response");
    for(int y=42;y<215;++y){
        int i=4*(488*y+120);
        expect(!std::memcmp(a+i,b+i,40*4),"An anchored face slid during the travel");
    }
    for(int x=33;x<382;++x)expect(b[4*(144*488+x)]==8,"Blur on nearer ink");
    expect(a[(122*488+90)*4+1]+25<b[(122*488+90)*4+1],
           "The farther contour failed to pass behind the support");
}
void checkTiling(){
    Sheet striped(1464,582),reference(1464,582);
    auto draw=[](cairo_t* c){
        Brush b(c);
        b.lineTo({14,11},{1400,545},12.8,0x401870,.76);
        b.oval(767,287,376,95,3.);b.fill(0xfad6ad,.67);
        b.oval(528,79,50,12,13.);b.fill(0x514773,.37);
    };
    draw(striped.ctx);
    scatter(striped,3.4,.19);
    depth::Distance::layer(reference.ctx,false,{0,0},{1464,582},3.4,.19,[&]{draw(reference.ctx);});
    auto a=striped.data(),b=reference.data();
    for(int i=0;i<1464*582*4;++i)
        expect(std::abs(int(a[i])-int(b[i]))<=1,"Visible seam across the light field");
}
} // namespace
int main()try{
    checkTime();checkPlanes();checkTiling();
    std::cout<<"Checked all section entries, camera continuity, a planted face, foreground ink and scattering.\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
