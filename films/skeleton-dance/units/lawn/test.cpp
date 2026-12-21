// c++ -std=c++17 test.cpp $(pkg-config --libs --cflags cairo) -o check
#include "program.hpp"
#include <cstring>
#include <cstdio>

namespace {
using namespace playphraseme;
void expect(bool ok,const char* why) {
    if(!ok)throw std::runtime_error(why);
}
void near(Point a,Point b) {
    expect(std::hypot(a.x-b.x,a.y-b.y)<.005,"Changed camera registration");
}
}

int main() try {
    panorama::Stage scene;
    const Cue before{6899,2757,0,3,false};
    const Cue seam{6902,2758,0,2,false};
    near(scene.camera(before),{0,0});
    near(scene.camera(seam),{18.24,.79});
    near(scene.camera({6901,2757,2,3,false}),{12.16,.79*2./3});
    near(scene.camera({6901,2757,2,3,true}),{0.,0.});
    near(scene.camera({6903,2758,1,2,false}),{18.45331,.70596});
    panorama::Background a(360),b(360);
    for(const auto& cue:{before,Cue{6900,2757,1,3,false},seam}) {
        a.draw({6391,2554,0,2,false});
        auto& x=a.draw(cue);
        b.draw({7539,3012,1,2,true});
        auto& y=b.draw(cue);
        expect(std::memcmp(x.data(),y.data(),size_t(488)*360*4)==0,"Restart moved the lawn");
    }
    std::puts("Camera hold, release, shared anchor and two cold starts checked.");
    return 0;
} catch(const std::exception& error) {
    std::fprintf(stderr,"%s\n",error.what());
    return 1;
}
