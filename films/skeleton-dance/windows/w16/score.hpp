#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <fstream>
#include <vector>

namespace quartet {
using namespace playphraseme;

// The private book contains only joint positions, contour knots and
// measurements on the camera plane. The last drawing is look-ahead.
struct Row {
    static constexpr size_t size=490;
    float v[size];
    int get(int field) const { return int(v[field]); }
    bool present() const { return v[7]!=0; }
    Point at(int field) const { return {v[field],v[field+1]}; }
};

class Book {
    static constexpr size_t count=4*323;
    std::vector<Row> rows;
public:
    Book():rows(count) {
        static_assert(sizeof(Row)==Row::size*4);
        const char* name=std::getenv("PLAYPHRASEME_W16");
        if(!name)throw std::runtime_error("Set PLAYPHRASEME_W16 to the private quartet measurements");
        std::ifstream in(name,std::ios::binary);
        char magic[8]{};
        std::uint64_t expected=0;
        in.read(magic,8);
        in.read(reinterpret_cast<char*>(&expected),8);
        const auto bytes=rows.size()*sizeof(Row);
        in.read(reinterpret_cast<char*>(rows.data()),bytes);
        if(!in||in.peek()!=EOF||std::string(magic,8)!="QUART.02")
            throw std::runtime_error("Incomplete w16 geometry");
        std::uint64_t h=14695981039346656037ull;
        auto raw=reinterpret_cast<const unsigned char*>(rows.data());
        for(size_t i=0;i<bytes;i++)h=(h^raw[i])*1099511628211ull;
        if(h!=expected||h!=0x0f13dd2a6ea45890ull)
            throw std::runtime_error("Different or damaged w16 geometry");
    }
    const Row& at(int n,int lane) const {
        return rows.at((std::clamp(n,3653,3975)-3653)*4+lane);
    }
};

// The lane denotes a single performer through the shot. In the front
// row the reveal order reads 1,3,4,2 from the left.
struct Pose {
    enum Style { peek,edge,free,splay,fist,grip,hip };
    enum Part { Dome,Shoulder,Elbow,Wrist,Tip,ShoulderR,ElbowR,WristR,TipR,
                Arch,Hip,Knee,Ankle,Toe,HipR,KneeR,AnkleR,ToeR };
    const Row &before,&from,&to,&after,&event;
    const double t,scale;
    const int key,lane,style;

    Pose(const Book& book,const Cue& cue,int who):
        before(book.at(cue.drawing-1,who)),from(book.at(cue.drawing,who)),
        to(book.at(cue.drawing+1,who)),after(book.at(cue.drawing+2,who)),
        event(cue.phase()<.5?from:to),t(cue.phase()),scale(lerp(from.v[1],to.v[1],t)),
        key(event.get(0)),lane(who),style(event.get(5)) {}
    double value(int i) const {
        double x=from.v[i],y=to.v[i];
        if(!t||x==y)return x;
        double slope=y-x;
        auto rate=[&](double v){return v*slope>0?2*v*slope/(v+slope):0.;};
        double l=before.present()?rate(x-before.v[i]):0.;
        double r=after.present()?rate(after.v[i]-y):slope;
        return lerp(x,y,ease(t))+t*(1-t)*(l*(1-t)-r*t);
    }
    Point pt(int i) const {return {value(i),value(i+1)};}
    Point joint(int k) const {
        int i=8+2*k;
        if(from.v[i+1]==0||to.v[i+1]==0)return event.at(i);
        return pt(i);
    }
    Point skull(int k) const {return pt(68+2*k);}
    Point cage(int k) const {
        if(!from.v[169])return event.at(168+2*k);
        return pt(168+2*k);
    }
    Point basin(int k) const {
        if(!from.v[363])return event.at(362+2*k);
        return pt(362+2*k);
    }
    bool nearLeg(int side) const {
        if(key>=3846&&key<=3854)return side==1;
        if(key>=3855&&key<=3861)return side==0;
        if(key>=3862&&key<=3868)return side==1;
        if(key>=3886&&key<=3891)return side==1;
        if(key>=3974)return side==0;
        return side==int(lane<2);
    }
};
} // namespace quartet
