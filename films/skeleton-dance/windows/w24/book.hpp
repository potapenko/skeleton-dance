#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace laugh {
using namespace playphraseme;
using Curve = std::vector<Point>;
struct Bounds {
    double l=1000, t=1000, r=-1000, b=-1000;
    void add(Point p) {
        l=std::min(l,p.x); t=std::min(t,p.y);
        r=std::max(r,p.x); b=std::max(b,p.y);
    }
    void add(const Curve& p) { for(Point v:p) add(v); }
    bool valid() const {return l<r && t<b;}
    double width() const {return r-l;}
    double height() const {return b-t;}
    Point middle() const {return {(l+r)*.5,(t+b)*.5};}
};
struct Stroke {
    std::string name;
    std::vector<Curve> lines;
    Bounds bounds;
};
struct DrawingKey {
    int id=0;
    std::vector<Stroke> strokes;
    std::map<std::string,std::size_t> names;
    const Stroke* find(const std::string& name) const {
        auto it=names.find(name);
        return it==names.end()?nullptr:&strokes.at(it->second);
    }
    const Bounds& box(const std::string& name) const {
        return strokes.at(names.at(name)).bounds;
    }
};
struct Exposure {
    int id,first,end;
    Point offset,left,right;
};

class Book {
    std::map<int,DrawingKey> keys;
    std::array<Exposure,384> sheet{};
    static void check(bool ok) {
        if(!ok)throw std::runtime_error("Missing or different laugh curves. Rebuild from the w24 packet.");
    }
public:
    explicit Book(uint64_t expected) {
        const char* path=std::getenv("PLAYPHRASEME_LAUGH");
        const char* root=std::getenv("WORK");
        check(path||root);
        std::ifstream input(path?std::string(path):std::string(root)+"/w24-study/bones.bin",
                            std::ios::binary|std::ios::ate);
        auto size=input.tellg();
        check(size>8&&size<8*1024*1024);
        std::vector<unsigned char> data(static_cast<std::size_t>(size));
        input.seekg(0);
        check(bool(input.read(reinterpret_cast<char*>(data.data()),size)));
        uint64_t digest=14695981039346656037ULL;
        for(auto c:data)digest=(digest^c)*1099511628211ULL;
        check(digest==expected);
        std::size_t at=0;
        auto word=[&](){
            check(at+2<=data.size());
            int value=data[at]+256*data[at+1];
            at+=2;
            return value;
        };
        auto number=[&](){
            int n=word();
            return (n>=32768?n-65536:n)/64.;
        };
        auto point=[&](){return Point{number(),number()};};
        auto label=[&](std::size_t count){
            check(count&&at+count<=data.size());
            std::string text(data.begin()+at,data.begin()+at+count);
            at+=count;
            return text;
        };
        check(label(8)=="LAUGH024"&&word()==384&&word()==44);
        int cursor=14747;
        for(auto& item:sheet){
            item={word(),word(),word(),point(),point(),point()};
            check(item.first==cursor&&item.end>cursor&&item.end<=15708);
            cursor=item.end;
        }
        check(cursor==15708);
        for(int i=0;i<44;++i){
            int id=word(),n=word();
            check(id>=5893&&id<6277&&keys.count(id)==0&&n>0&&n<512);
            DrawingKey& key=keys[id];
            key.id=id;
            for(int j=0;j<n;++j){
                Stroke s;
                s.name=label(word());
                check(key.names.emplace(s.name,key.strokes.size()).second);
                int nlines=word();
                check(nlines>0&&nlines<1024);
                for(int k=0;k<nlines;++k){
                    int knots=word();
                    check(knots>=3&&knots<8192);
                    Curve shape;
                    shape.reserve(knots);
                    for(int a=0;a<knots;++a)shape.push_back(point());
                    if(k==0)s.bounds.add(shape);
                    s.lines.push_back(std::move(shape));
                }
                key.strokes.push_back(std::move(s));
            }
            check(key.find("crown")&&key.find("left-socket")&&key.find("right-socket")&&key.find("nose"));
        }
        check(at==data.size());
        for(const auto& row:sheet)check(keys.count(row.id)==1);
    }
    const Exposure& sample(int drawing) const {
        return sheet.at(std::clamp(drawing,5893,6276)-5893);
    }
    const DrawingKey& pose(int drawing) const {return keys.at(sample(drawing).id);}
};
} // namespace laugh
