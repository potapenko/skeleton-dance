// Exercise actual C++ drawings without reference pixels or a video decoder.
#include "../films/skeleton-dance/units/owl/program.hpp"
#include <cstdio>
#include <cstring>

namespace {
using namespace owl;
void expect(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
int y(Sheet& im,int x,int row){
    auto b=im.data()+4*(row*im.width+x);
    return (29*b[0]+150*b[1]+77*b[2]+128)/256;
}
int light(Sheet& s,int l,int t,int r,int b,int threshold){
    int count=0;
    for(int j=t;j<b;++j)for(int i=l;i<r;++i)count+=y(s,i,j)>threshold;
    return count;
}
void clockTest(){
    for(int i=0;i<192;++i){
        const auto cue=sample(starts[i]);
        expect(cue.drawing==449+i&&cue.step==0,"A source position has drifted");
    }
    expect(sample(0).globalFrame==1124&&sample(479).globalFrame==1603,"Wrong study boundaries");
    expect(sample(157).drawing==512&&sample(280).drawing==561,"Missed the continuous joins");
}
void blinking(){
    Scene film(360);
    for(int i:{0,80,81,82,83,84,85,86,120,121,122,123,124,125}){
        auto& image=film.draw(i);
        expect(light(image,0,80,488,275,170)==0,"Light visible through closed lids");
    }
    for(int i:{5,12,20,27,40,55,101,112,132,140,155}){
        auto& image=film.draw(i);
        for(int offset:{0,244}){
            expect(light(image,offset,128,offset+125,206,237)>120,"Missing white reflection");
            expect(light(image,offset+110,125,offset+150,206,60)<3050,"Pupil disappeared");
        }
    }
    int wide=light(film.draw(20),0,32,488,312,123);
    int small=light(film.draw(40),0,32,488,312,123);
    expect(small>wide+22300,"Pupils did not contract together");
    Direction off;off.glints=false;
    Scene noGlints(360,off);
    auto& a=film.draw(182);auto& b=noGlints.draw(182);
    expect(y(a,153,165)>y(b,153,165)+12,"Reflection no longer reaches the iris");
    expect(y(a,224,189)==y(b,224,189),"Reflection changed the rest of the face");
}
void mechanics(){
    double peak=0.;
    int active=0,anchors=0;
    for(int n=0;n<frames;++n){
        Cue time=sample(n);
        if(time.drawing<558)continue;
        anchors+=time.step==0;
        for(int side=0;side<2;++side){
            double last=-1.;
            for(size_t i=0;i<10;++i){
                const auto a=Wings::sample(time.drawing,side,i);
                const auto b=Wings::sample(time.drawing+1.,side,i);
                const auto p=Wings::sample(time.pose(),side,i);
                const auto q=Wings::driven(time,side,i,true);
                const auto shaft=Shaft::follow(time,side,i,{a.x,a.y},{b.x,b.y},{p.x,p.y},p.depth);
                const double distance=std::hypot(p.x-q.x,p.y-q.y);
                expect(std::abs(std::hypot(shaft.tip.x-shaft.root.x,shaft.tip.y-shaft.root.y)
                       -shaft.length)<1e-9,"The shaft stretched or lost its root");
                expect(q.y>last,"A moving feather crossed its neighbour");
                last=q.y;
                if(!time.step||(a.x==b.x&&a.y==b.y))expect(distance<1e-9,"Inertia moved a key or a hold");
                else if(distance>.01)++active;
                peak=std::max(peak,distance);
            }
        }
    }
    expect(anchors==83&&active>80&&peak>.06&&peak<1.72,"Unexpected influence of the shaft model");
    std::printf("%d anchored wing drawings. Peak tip deflection %.3f camera pixels.\n",anchors,peak);
}
void wings(){
    int flares=0,rest=0;
    for(int i=606;i<640;++i){
        bool open=(i%4)<2;
        double level=flutter(i);
        expect(level==double(open),"Feather timing no longer follows the paired drawings");
        if(open)++flares;else ++rest;
        for(int side:{0,1}){
            double last=0;
            int count=0;
            for(int j=0;j<10;++j){
                FlightFeather tip=Wings::sample(i,side,j);
                expect(tip.y>last,"Wing stations have crossed");
                last=tip.y;
                count+=tip.depth>0;
            }
            expect(count==(open?(side?8:10):0),"Missing or additional tip in the ruffle");
        }
    }
    expect(flares==16&&rest==18,"Missing a recurrence");
    Scene view(360);
    for(int n=280;n<480;n+=3){
        auto& v=view.draw(n);
        for(int k=249;k<290;++k)expect(y(v,245,k)<67,"Floating above the wood");
        expect(y(v,151,190)>164,"Wing blocks the moon outside its extent");
    }
    Direction empty;empty.eyes=false;empty.bird=false;
    Scene background(360,empty);
    expect(y(background.draw(355),245,235)>175,"Background still contains the owl");
    auto& initial=view.draw(400);
    std::vector<unsigned char> copy(initial.data(),initial.data()+488*360*4);
    view.draw(43);
    expect(std::memcmp(copy.data(),view.draw(400).data(),copy.size())==0,"Cold start changed the pose");
}
}
int main()try{
    clockTest();blinking();mechanics();wings();
    std::puts("Owl clock, lids, pupils, glints, feather counts, support and restarts passed.");
    return 0;
}catch(const std::exception& e){
    std::fprintf(stderr,"%s\n",e.what());return 1;
}
