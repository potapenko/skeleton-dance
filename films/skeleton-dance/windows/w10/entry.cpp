// Cold-start check for the first in-between after the cat study.
#include "program.hpp"
#include <cstdio>
#include <cstring>
#include <vector>

int main(){
    constexpr int scale=6;
    constexpr int width=488*scale,height=360*scale;
    constexpr size_t count=size_t(width)*height*4;
    std::vector<unsigned char> entry(count),next(count);
    const playphraseme::Cue first{5761,2302,0,2,false};
    const playphraseme::Cue between{5762,2302,1,2,false};
    auto project=[&](cats::Style style) {
        assignment::Player take(height,style);
        std::memcpy(entry.data(),take.draw(first).data(),count);
        std::memcpy(next.data(),take.draw(between).data(),count);
    };
    project({});
    {
        assignment::Player cold(height);
        if(std::memcmp(next.data(),cold.draw(between).data(),count))return 3;
    }
    {
        cats::Scene pilot(height);
        if(std::memcmp(entry.data(),pilot.draw(first).data(),count))return 4;
    }
    int misses=0;
    auto compare=[&](int x,int y,int w,int h,const char* label,bool fixed){
        int changes=0;
        for(int v=y*scale;v<(y+h)*scale;++v)
            for(int u=x*scale;u<(x+w)*scale;++u){
                size_t offset=(size_t(v)*width+u)*4;
                changes+=std::memcmp(&entry[offset],&next[offset],4)!=0;
            }
        std::printf("%s: %d changed native pixels\n",label,changes);
        if((changes>0)==fixed)++misses;
    };
    compare(116,99,31,23,"Left pupil",true);
    compare(326,99,32,23,"Right pupil",true);
    compare(167,64,132,171,"Visitor",true);
    compare(64,144,356,100,"Stone and feet",true);
    compare(0,235,488,125,"Set",true);
    compare(0,0,151,99,"Left coat",false);
    compare(325,0,163,99,"Right coat",false);
    compare(151,0,170,63,"Sprig",false);
    // The cuff crosses the moon. Test both the revealed patch and
    // the entire backing surface after removing its occluder.
    compare(423,67,65,65,"Cuff against moon",false);
    compare(423,97,65,35,"Moon and tail below cuff",true);
    cats::Style hidden;
    hidden.right=false;
    project(hidden);
    compare(423,67,65,65,"Moon without cuff",true);
    return misses?1:0;
}
