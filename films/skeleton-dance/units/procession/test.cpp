#include "program.hpp"
#include <cstdio>
#include <cstring>

namespace {
using namespace playphraseme;
void require(bool ok,const char* why) {
    if(!ok)throw std::runtime_error(why);
}
Cue cue(int n,int step=0,bool held=false) {
    return {0,n,step,3,held};
}
bool same(Point a,Point b) {
    return a.x==b.x && a.y==b.y;
}
}

int main() try {
    procession::Camera camera;
    const auto at=[&](int i){return camera.at(cue(i));};
    for(auto [a,b]:{std::pair{3653,3845},{3956,4044},{4333,4873},{4930,4933},
                    {5102,5133},{5893,6276},{6277,6516},{7237,7496},{7587,7806}}){
        for(int n=a;n<b;++n){
            require(same(at(n),at(a)),"A held drawing moved its background");
            require(same(camera.at(cue(n,2)),at(a)),"Motion between two held samples");
        }
    }
    for(auto [a,b]:{std::pair{3653,5389},{5893,6277},{6277,6517},{6517,6697},{7237,7807}}){
        for(int n=a;n<b;++n){
            auto p=at(n),q=at(std::min(n+1,b-1));
            require(std::abs(q.x-p.x)<70.,"Discontinuous wrap of the moving set");
            require(same(p,camera.at(cue(n,2,true))),"A hard cut moved the background");
            auto prior=p;
            for(int i=1;i<=2;++i){
                Point r=camera.at(cue(n,i));
                require((q.x-r.x)*(r.x-prior.x)>=-1e-7,"Reversed horizontal step");
                require((q.y-r.y)*(r.y-prior.y)>=-1e-7,"Reversed vertical step");
                prior=r;
            }
        }
    }
    require(at(4874).x<at(4873).x && at(5134).x>at(5133).x,"Missing reversal");
    require(at(7497).x<at(7496).x && at(7587).x<at(7586).x,"Race did not reach the grave");
    require(at(6544).y<at(6517).y-8,"Lost the rise of the set during the split");
    bool refused=false;
    try{at(5389);}catch(const std::out_of_range&){refused=true;}
    require(refused,"Used the moving roll for the percussion scene");
    procession::Background a(360),b(360);
    for(int n: {3653,3975,4334,4594,4874,5134,6500,7588}){
        a.draw(cue(3900));b.draw(cue(6240));
        auto& l=a.draw(cue(n,1));
        auto& r=b.draw(cue(n,1));
        require(std::memcmp(l.data(),r.data(),488*360*4)==0,"Warm and cold clocks disagree");
    }
    std::puts("Checked 3110 camera anchors, intermediate motion, holds, cuts and independent launches.");
    return 0;
} catch(const std::exception& error) {
    std::fprintf(stderr,"%s\n",error.what());return 1;
}
