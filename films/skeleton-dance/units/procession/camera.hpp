#pragma once
#include "../lawn/paint.hpp"
#include <cstring>

namespace procession {
using namespace playphraseme;

// Horizontal coordinates describe the left edge of the camera on the
// unwrapped paper. Vertical offsets move the horizon down on the screen.
class Camera {
    static constexpr int first=3653, stop=7807;
    std::array<Point,stop-first> table{};
    static std::pair<int,int> extent(int n) {
        if(n>=3653 && n<5389)return {3653,5389};
        if(n>=5893 && n<6277)return {5893,6277};
        if(n>=6277 && n<6517)return {6277,6517};
        if(n>=6517 && n<6697)return {6517,6697};
        if(n>=7237 && n<7807)return {7237,7807};
        throw std::out_of_range("No procession camera at this exposure");
    }
public:
    Camera(){
        const char* path=std::getenv("PLAYPHRASEME_PROCESSION");
        const char* root=std::getenv("WORK");
        if(!path&&!root)throw std::runtime_error("Set WORK for the procession camera");
        std::ifstream input(path?std::string(path):std::string(root)+"/procession-study/camera.bin",
                            std::ios::binary);
        std::array<unsigned char,31108> rows;
        if(!input.read(reinterpret_cast<char*>(rows.data()),rows.size()) || input.peek()!=EOF)
            throw std::runtime_error("Missing or incomplete procession camera");
        uint64_t check=14695981039346656037ULL;
        for(auto c:rows)check=(check^c)*1099511628211ULL;
        if(check!=0x4c97a764c99cd417ULL || std::memcmp(rows.data(),"PANROLL1",8))
            throw std::runtime_error("Different procession camera");
        for(size_t i=8;i<rows.size();i+=10){
            int32_t n,x;
            int16_t y;
            std::memcpy(&n,&rows[i],4);
            std::memcpy(&x,&rows[i+4],4);
            std::memcpy(&y,&rows[i+8],2);
            table.at(n-first)={x/16.,y/16.};
        }
    }
    Point at(Cue cue)const{
        const int n=cue.drawing;
        const auto limits=extent(n);
        auto knot=[&](int j){
            Point p=table[std::clamp(j,limits.first,limits.second-1)-first];
            return Mark{double(j),p.x,p.y};
        };
        if(cue.held||cue.step==0)return table[n-first];
        return motion(cue.pose(),{knot(n-1),knot(n),knot(n+1),knot(n+2)});
    }
};
} // namespace procession
