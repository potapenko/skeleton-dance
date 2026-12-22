#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace four_faces {
using namespace playphraseme;
using Loop = std::vector<Point>;
using Wash = std::vector<Loop>;
using Ground = std::array<Wash,23>;
constexpr Color outline=0x0a0820;

struct KeyHead {
    Point axis;
    Loop profile;
};
struct Curves {
    std::array<KeyHead,80> flight;
    Ground clearing, marker;

    static Loop knots(std::istream& file) {
        unsigned n;
        if(!(file>>n)||n<3||n>24000) throw std::runtime_error("Malformed w15 contour");
        Loop path(n);
        for (auto& p:path) {
            int x,y;
            if(!(file>>x>>y)) throw std::runtime_error("Truncated w15 contour");
            p={x/32.,y/32.};
        }
        return path;
    }
    Curves() {
        const char* name=std::getenv("PLAYPHRASEME_W15_CURVES");
        if(!name) throw std::runtime_error("Set PLAYPHRASEME_W15_CURVES to the private w15 construction");
        std::ifstream input(name,std::ios::binary);
        if(!input) throw std::runtime_error("Missing w15 curves");
        std::string data{std::istreambuf_iterator<char>(input),{}};
        uint64_t checksum=14695981039346656037ull;
        for(unsigned char ch:data) checksum=(checksum^ch)*1099511628211ull;
        if(checksum!=0x2858cb5e91c61198ull) throw std::runtime_error("Rebuild w15 curves from the pinned packet");
        std::istringstream file(data);
        std::string header;
        if(!(file>>header)||header!="w15-v1") throw std::runtime_error("Wrong w15 curve version");
        for(auto& pose:flight) {
            file>>pose.axis.x>>pose.axis.y;
            pose.profile=knots(file);
            if(pose.profile.size()!=48) throw std::runtime_error("Unmatched w15 radial supports");
        }
        for(auto* landscape:{&clearing,&marker}) for(auto& bank:*landscape) {
            unsigned n;
            if(!(file>>n)||n>10000) throw std::runtime_error("Invalid w15 bank");
            while(n--) bank.push_back(knots(file));
        }
        if(file>>header) throw std::runtime_error("Unassigned drawing");
    }
};

struct Pencil:Brush {
    bool flat;
    Color dark() const {return flat?0x161616:outline;}
    Pencil(cairo_t* cr,bool mono):Brush(cr),flat(mono){}
    // Keep the pointed returns on grass, bone and lettering. Construct the
    // tangents from neighbouring knots and cap them at the shorter edge.
    void loop(const Loop& a,double tension=.17) {
        const auto n=a.size();
        auto handle=[&](size_t i){
            Point u=a[(i+n-1)%n],v=a[i%n],w=a[(i+1)%n];
            auto length=[](Point p){return std::hypot(p.x,p.y);};
            double limit=.43*std::min(length(v-u),length(w-v));
            return (w-u)*std::min(tension,limit/std::max(.001,length(w-u)));
        };
        m(a[0]);
        Point from=handle(0);
        for(size_t i=1;i<=n;++i){
            Point end=a[i%n],to=handle(i);
            b(a[i-1]+from,end-to,end);
            from=to;
        }
        close();
    }
    void wash(const Wash& paths, Color tint, double opacity) {
        Layer state(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        for(const auto& path:paths)loop(path,.135);
        fill(tint,opacity);
    }
    void greyLight(Point centre, double r, double border, Point direction={-.22,-.23}){
        if(flat){fillEdge(0xd2d2d2,border,dark());return;}
        Point sun=centre+direction*r;
        Gradient shade(sun.x,sun.y,1.58*r);
        shade.at(0,0xfff7da);shade.at(.39,0xfff0ce);
        shade.at(.68,0xf3e2c0);shade.at(.86,0xdfcaa9);shade.at(1,0xcdb9a1);
        fillEdge(shade,border,outline);
    }
};
} // namespace four_faces
