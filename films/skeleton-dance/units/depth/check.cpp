#include "fence.hpp"
#include "marker.hpp"
#include <iostream>
#include <cstring>

using namespace playphraseme;
using namespace playphraseme::depth;

namespace {
void require(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F> void reject(F action,const char* why){
    try {action();}
    catch(const std::invalid_argument&){return;}
    throw std::runtime_error(why);
}
void relations(){
    Air air{0xa0aeb5,.36,1.4,.2};
    Camera study{4,.5};
    Scene s(study,air);
    Bounds box{{0,0},{64,64}};
    std::string drawOrder;
    auto tell=[&](const Exposure& x){drawOrder+=x.object.name;};
    s.add({"lawn",Material::soil,.3},box,tell);
    s.add({"grave",Material::stone,0,Relation::planted,"lawn"},box,tell);
    s.add({"tower",Material::plaster,.6},box,tell);
    s.add({"bell",Material::metal,0,Relation::suspended,"tower"},box,tell);
    s.add({"rail",Material::timber,.8},box,tell);
    s.add({"tip",Material::foliage,0,Relation::carried,"rail"},box,tell);
    s.add({"bat",Material::actor,.1},box,tell);
    require(s.at("lawn").shift==s.at("grave").shift,"Detached stone");
    require(s.at("bell").shift==s.at("tower").shift,"Detached suspension");
    require(s.at("tip").shift==s.at("rail").shift,"Detached shoot");
    require(s.at("rail").blur>s.at("grave").blur&&s.at("bat").blur==0.,"Incorrect focus");
    require(s.at("rail").transmission<s.at("grave").transmission,"Reversed extinction");
    require(Camera{}.offset(.97)==0.&&study.offset(.8)>study.offset(.3),"Incorrect projection");
    reject([&]{s.add({"bad",Material::stone,0,Relation::planted,"bat"},box,tell);},"Invalid soil accepted");
    reject([&]{s.add({"new",Material::timber,0,Relation::carried,"absent"},box,tell);},"Missing parent accepted");
    reject([&]{s.add({"tower",Material::plaster,.6},box,tell);},"Repeated label accepted");
    reject([&]{s.add({"distant",Material::stone,2},box,tell);},"Invalid optical depth accepted");
    Sheet page(64,64);
    s.draw(page.ctx,false);
    require(drawOrder=="railtiptowerbelllawngravebat","Overlap order changed");
    drawOrder.clear();
    s.draw(page.ctx,false,"bell");
    require(drawOrder=="bell","Isolation exposed another part");
    reject([&]{s.draw(page.ctx,false,"unknown");},"Unknown object selected");
}
void contacts(){
    const Marker block{"old-stone",{12,14},{20,12},{37,11},{{11,46},{38,44},1.8,6421},19,.9};
    block.validate();
    auto floating=block;
    floating.contact.right.y=10;
    reject([&]{floating.validate();},"Inverted stone accepted");
    auto misplaced=block;
    misplaced.footSeam=41;
    reject([&]{misplaced.validate();},"Seam beyond the foot");
    auto render=[&](Sheet& page,bool soft){
        auto c=page.ctx;
        Brush ink(c);ink.paint(0x929696);
        Air air{0xacb7cd,.3,soft?1.25:0.,.16};
        Scene s({},air);
        s.add({"bed",Material::soil,.72},{{0,0},{64,64}},[](const Exposure&){});
        Mason(c,false).plant(s,"bed",block,{0xc4c6cd,0x373047,0x737685},air);
        s.draw(c,false);
        // The penumbra reaches rows 57 and 58. Cover both backgrounds
        // with one opaque foreground patch before testing the stroke.
        ink.poly({{0,56},{64,56},{64,64},{0,64}});ink.fill(0x929696);
        ink.lineTo({0,59.5},{64,59.5},1.,0x080808);
        page.check();
    };
    Sheet sharp(64,64),a(64,64),b(64,64);
    render(a,true);render(sharp,false);render(b,true);
    require(!std::memcmp(a.data(),b.data(),64*64*4),"History leaked between draws");
    require(std::memcmp(a.data(),sharp.data(),64*64*4)!=0,"No depth response");
    require(!std::memcmp(a.data()+57*64*4,sharp.data()+57*64*4,7*64*4),"Foreground edge blurred");
    for(int x=1;x<63;++x){
        require(a.data()[(59*64+x)*4+1]==8,"Ink did not survive a foreground crossing");
        require(a.data()[(58*64+x)*4+1]==0x96&&a.data()[(60*64+x)*4+1]==0x96,
                "An extra edge appeared next to the foreground");
    }
    auto sample=sharp.data();
    int dark=0;
    for(int x=22;x<35;++x){
        double y=block.contact.surface(x+.5);
        int i=4*(64*int(y)+x);
        int valley=std::min(sample[i-3*256+1],sample[i+3*256+1])-sample[i+1];
        if(valley>44)++dark;
    }
    require(dark<6,"Solid stroke across soil");
    Support near{{15,10},7,{{19,6},{8,27},2},{{11,5},{22,27},2}};
    Support far{{50,13},4,{{54,10},{45,24},1.4},{{45,9},{56,24},1.4}};
    Course rail{1,.32,.015};
    require(Fence::seat(near,rail).y==17&&Fence::seat(far,rail).y==17,
            "Rail no longer seated");
    require(Fence::thickness(near,rail)>Fence::thickness(far,rail),"Reverse perspective");
}
} // namespace
int main()try{
    relations();contacts();
    std::cout<<"Depth, contact, projection, isolation and repeatability checked.\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
