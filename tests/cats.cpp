// Focused, deterministic checks using the C++ scene only. No film or SVG input.
#include "../films/skeleton-dance/scene.hpp"
#include <cstdio>
#include <cstring>

namespace {
using namespace cats;
void expect(bool ok,const char* message){
    if(!ok)throw std::runtime_error(message);
}
Color pixel(Sheet& frame,int x,int y) {
    auto p=frame.data()+4*(y*frame.width+x);
    return Color(p[0])|(Color(p[1])<<8)|(Color(p[2])<<16);
}
void checkClock(){
    for(int n=0;n<frames;++n){
        double t=exposure(n);
        expect(t>=first&&t<2302 && (!n||t>exposure(n-1)),"Non-monotone clock");
    }
    for(int i=0;i<192;++i)
        expect(exposure(anchors[i])==2110+i,"Incorrect anchor");
    expect(exposure(118)==2157&&exposure(246)==2208,"Check the cat and visitor entries");
    for(double t=0;t<=4;t+=.03125) {
        double a=track(t,{{0,1},{2,3},{3,3},{4,0}});
        expect(a>=0&&a<=3 && (t<2||t>3||a==3),"Interpolation disturbed a hold");
    }
    for(int n:{-1,480}){
        bool rejected=false;
        try{(void)exposure(n);}catch(const std::out_of_range&){rejected=true;}
        expect(rejected,"Out-of-range exposure");
    }
    expect(sample(128).globalFrame==5408&&sample(128).drawing==2161,"Profile benchmark");
    expect(timing.sample(5409,true).phase()==0&&timing.sample(5409).phase()==.5,
           "Held exposure used the next pose");
    std::array<int,4> invalid{0,2,2,4};
    bool rejected=false;
    try{Clock<4> bad(invalid,100,200);}catch(const std::invalid_argument&){rejected=true;}
    expect(rejected,"Duplicate exposure accepted");
}
int runs(Sheet& frame,int l,int r,int y,bool light) {
    int count=0;
    bool on=false;
    for(int x=l;x<r;++x) {
        auto g=channel(pixel(frame,x,y),8);
        bool inside=light?g>.60:g<.21;
        count+=inside&&!on;
        on=inside;
    }
    return count;
}
void checkParts(){
    Scene full(360);
    // The first pose previously passed its eye test despite a lost ear.
    auto& opening=full.draw(0);
    expect(channel(pixel(opening,87,116),8)<.24,"Missing swept ear");
    expect(channel(pixel(opening,107,107),8)<.24,"Missing upper ear");
    expect(channel(pixel(opening,101,108),8)>.26,"Ear gap was filled");
    expect(channel(pixel(opening,139,128),8)>.28,"Added round nose");
    auto eyeRange=[&](int n){
        auto& f=full.draw(n);
        int lo=255,hi=0;
        for(int x=377;x<392;++x)for(int y=120;y<130;++y){
            int g=(pixel(f,x,y)>>8)&255;
            lo=std::min(lo,g);hi=std::max(hi,g);
        }
        return hi-lo;
    };
    for(int offset:{0,20}){
        expect(eyeRange(10+offset)>84&&eyeRange(13+offset)<12&&eyeRange(15+offset)>84,
               "An eye or the moon shows through the passing paw");
    }
    auto& profile=full.draw(128);
    expect(runs(profile,119,151,180,false)==2,"Forelegs merged during the bend");
    expect(channel(pixel(profile,166,156),8)>.70,"Eye shifted");
    for(int y=166;y<170;++y)for(int x=150;x<164;++x)
        expect(channel(pixel(profile,x,y),8)<.09,"Extra smile on the cheek");
    for(int n:{445,479}){
        auto& cat=full.draw(n);
        for(int y:{165,173}){
            expect(runs(cat,75,157,y,true)==4,"Left legs fused");
            expect(runs(cat,319,399,y,true)==4,"Right legs fused");
        }
    }
    auto& raised=full.draw(408);
    int tips=0;
    for(int y=60;y<90;++y)for(int x=50;x<120;++x)
        tips+=channel(pixel(raised,x,y),8)<.16;
    expect(tips>30,"The lifted coat is clipped at the top of the old mask");
    expect(channel(pixel(raised,487,90),8)<.21,"Tail clipped at the mirrored boundary");
}
void checkArticulation(){
    Scene full(720);
    for(int n:{323,348,361,366,479}){
        VisitorPose pose(exposure(n));
        auto& frame=full.draw(n);
        auto surface=[&](double y){
            return pixel(frame,479,int(2*(pose.top+y*pose.scaleY)));
        };
        for(int shift:{0,8,16}){
            double top=channel(surface(43.5),shift);
            double chin=channel(surface(52.),shift);
            expect(chin>.70&&std::abs(top-chin)<.06,"Disconnected chin lighting");
        }
    }
    // Resistance at contact and a quick roll over the stone.
    Scene low(360);
    for(auto sample:std::array<std::pair<int,int>,5>{{{210,145},{213,137},{231,157},{233,177},{238,169}}}){
        auto& frame=low.draw(sample.first);
        int y=108;
        while(y<195&&!runs(frame,188,235,y,false))++y;
        expect(std::abs(y-sample.second)<=3,"Changed hand timing");
    }
}
void checkLight(){
    Style empty;empty.left=empty.right=empty.visitor=false;
    Style tint;tint.sky=0x4d9ca4;
    Style leftKey;leftKey.lightX=22.;
    Style solo;solo.left=false;
    Scene full(360),set(360,empty),blue(360,tint),other(360,leftKey),right(360,solo);
    Sheet& a=full.draw(118);
    Sheet& b=set.draw(118);
    Sheet& lit=blue.draw(118);
    Sheet& relit=other.draw(118);
    Sheet& half=right.draw(118);
    // The interior of the openings at 360 lines, excluding half-covered
    // pixels on the hind knee and the inner edges of the forelegs.
    for(int x:{119,120,121,122,123,138,333,347,348,349,350,351}){
        for(int y=158;y<=178;y+=4){
            expect(pixel(a,x,y)==pixel(b,x,y),"Aperture is not transparent to its own set");
            expect(pixel(a,x,y)!=pixel(lit,x,y),"Sky change missed an aperture");
        }
    }
    for(int x:{102,134,145,325,337,368}){
        expect(pixel(a,x,164)==pixel(lit,x,164),"Sky leaking into the coat");
        expect(channel(pixel(a,x,164),8)<.22,"Lost dark leg");
    }
    expect(pixel(a,162,135)==pixel(lit,162,135),"Sky leaking into the eye");
    expect(channel(pixel(a,165,138),8)>.74,"Lost eye");
    expect(pixel(a,148,203)!=pixel(b,148,203),"Lifted support paw");
    int change=0;
    for(int y=115;y<=187;++y)for(int x=71;x<173;++x){
        expect(pixel(b,x,y)==pixel(half,x,y),"Removing a cat left residue");
        expect(pixel(a,470-x,y)==pixel(half,470-x,y),"Removing the other cat changed this one");
        if(pixel(a,x,y)!=pixel(relit,x,y))++change;
    }
    expect(change>100,"Inert light direction");
    std::vector<unsigned char> firstImage(a.data(),a.data()+488*360*4);
    full.draw(423);
    expect(!std::memcmp(firstImage.data(),full.draw(118).data(),firstImage.size()),
           "Random access changed static texture or motion");
}
void checkAction(){
    Style noVisitor;noVisitor.visitor=false;
    Style flat;flat.flat=true;
    Scene lit(360),other(360,noVisitor),unlit(360,flat);
    expect(std::memcmp(lit.draw(190).data(),other.draw(190).data(),488*360*4)==0,
           "The visitor leaked into the preceding action");
    expect(std::memcmp(lit.draw(323).data(),other.draw(323).data(),488*360*4)!=0,
           "No visitor after the rise");
    expect(std::memcmp(lit.draw(118).data(),unlit.draw(118).data(),488*360*4)!=0,
           "The flat and lit views have the same pixels");
    for(int n=80;n<=405;n+=4) {
        Sheet& frame=lit.draw(n);
        for(int x:{101,144,326,369})
            expect(channel(pixel(frame,x,200),8)<.26,"Planted paw changed under load");
    }
    for(int n:{258,301,348,359,406,462}){
        VisitorPose pose(exposure(n));
        expect(pose.wrist.y==194,"Wrist lost contact");
    }
    for(int n=238;n<frames;++n){
        VisitorPose pose(exposure(n));
        expect(pose.wrist.x==VisitorPose::gripX,"Hand slid along the stone");
    }
    // The visitor's elbows cross behind the two noses, not over them.
    for(int n:{281,303,343,348}){
        auto& cast=lit.draw(n);
        auto& without=other.draw(n);
        for(int left:{169,289}){
            int samples=0;
            for(int x=left;x<left+13;++x)for(int y=124;y<180;++y){
                if(channel(pixel(without,x,y),8)>.09)continue;
                ++samples;
                expect(channel(pixel(cast,x,y),8)<.16,"Foreground muzzle occluded by the visitor");
            }
            expect(samples>=12,"Missing muzzle in the actor-only view");
        }
    }
    expect(VisitorPose(exposure(348)).top<4,"Missed the top of the vault");
    Sheet& bare=lit.draw(447);
    for(int x:{100,143,327,370})expect(channel(pixel(bare,x,201),8)>.67,"Fur did not clear");
}
void checkRim(){
    // A known straight edge makes it easy to catch visible steps in the
    // high-resolution light. Test both facing directions and the untouched gap.
    for(int sign:{-1,1}){
        Sheet sheet(240,240);
        Brush d(sheet.ctx);d.scale(6,6);d.paint(0x694579);
        Gradient flat(0,0,0,40);flat.at(0,0x0c0c18);flat.at(1,0x0c0c18);
        d.silhouette([&]{
            cairo_rectangle(d.c,5,5,30,12);
            cairo_rectangle(d.c,5,21,30,15);
            d.fill(0xffffff);
        },flat,{sign*.65,.82},0xffe4c2,.86);
        for(int y:{30,126}){
            int last=255, changes=0;
            for(int i=0;i<24;++i){
                int red=int(pixel(sheet,120,y+i)>>16);
                expect(red<=last,"Rim turned back into a bright line");
                if(red<last)++changes;
                last=red;
            }
            expect(changes>=12&&last<=17,"Rim lost its gradient");
        }
        expect(pixel(sheet,120,114)==0x694579,"Glow spilled across an aperture");
        expect(pixel(sheet,120-sign*89,60)!=pixel(sheet,120+sign*89,60),
               "Side lighting lost direction");
    }
}
}
int main() try {
    checkClock();checkLight();checkAction();checkParts();checkArticulation();checkRim();
    std::puts("Clock, isolations, surface controls, support, grip, vault, coats and rim passed.");
    return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
