#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <fstream>
#include <string>

namespace stride {
using namespace playphraseme;
using Loop = std::vector<Point>;
using Outline = std::vector<Loop>;

// All bindings are on the reference camera. A and B follow the moving
// chains, not left and right on screen. A segment may disappear in profile.
enum Joint {
    Dome, Chin, Collar, Ribs, Pelvis,
    ElbowA, WristA, HandA, ElbowB, WristB, HandB,
    KneeA, AnkleA, ToeA, KneeB, AnkleB, ToeB, Count
};
using Rig = std::array<Point, Count>;
struct Pose {
    int drawing;
    Rig pins;
    std::array<double,4> tread{};
    Outline surface, ink, accents;
};
struct Keyframe {
    int id;
    Point registration, pan;
};

class Measurements {
    std::ifstream file;
    // The private rebuilder verifies SHA-256. Pin the exact same binary
    // here as well so a restarted block cannot silently change its art.
    static constexpr uint64_t identity=0x48f337178a6e15b8ULL;
    void bind() {
        uint64_t hash=14695981039346656037ULL;
        std::array<unsigned char,8192> bytes;
        while(file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()) || file.gcount()) {
            for(std::streamsize i=0;i<file.gcount();i++)
                hash=(hash^bytes[i])*1099511628211ULL;
        }
        if(!file.eof() || hash!=identity)
            throw std::runtime_error("Missing or altered stride geometry");
        file.clear();
        file.seekg(0);
    }
    template<class T> T read() {
        T result;
        if (!file.read(reinterpret_cast<char*>(&result), sizeof(T)))
            throw std::runtime_error("Incomplete stride measurements");
        return result;
    }
public:
    Measurements() {
        auto path = std::getenv("PLAYPHRASEME_W12");
        if (!path) throw std::runtime_error("Set PLAYPHRASEME_W12 to the private stride study");
        file.open(path, std::ios::binary);
        bind();
        char tag[8];
        if (!file.read(tag, 8) || std::string(tag, 8) != "STRIDE01")
            throw std::runtime_error("Wrong stride study");
    }
    int number(int lo, int hi) {
        int n = read<int32_t>();
        if(n < lo || n > hi) throw std::runtime_error("Bad stride index");
        return n;
    }
    Point point() {
        double x = read<float>(), y = read<float>();
        if (!std::isfinite(x) || !std::isfinite(y))
            throw std::runtime_error("Bad stage coordinate");
        return {x,y};
    }
    Outline curves() {
        Outline out(number(0, 20000));
        for(auto& loop:out) {
            loop.resize(number(3, 30000));
            for(auto& p:loop) p = {read<int16_t>() / 16., read<int16_t>() / 16.};
        }
        return out;
    }
    void finish() {
        if (file.peek() != EOF) throw std::runtime_error("Unexpected stride data");
    }
};

class Score {
public:
    static constexpr int first=2758, last=3012;
    // The pale stone behind the right temple is also visible on the
    // opposite leg phase. Remove its sliver and connect the two surviving
    // tangents at the back of the crown, without altering the cheek.
    static void crown(Pose& pose) {
        auto& shapes=pose.surface;
        shapes.erase(std::remove_if(shapes.begin(),shapes.end(),[](const Loop& p) {
            return std::all_of(p.begin(),p.end(),[](Point v) {
                return v.x>244 && v.y>106 && v.y<110;
            });
        }),shapes.end());
        for (auto& path:shapes) {
            if (path.size()<40) continue;
            auto start=std::find_if(path.begin(),path.end(),[](Point v) {
                return v.x>238 && v.x<241 && v.y>106 && v.y<107;
            });
            if(start==path.end()) continue;
            auto end=std::find_if(start,path.end(),[](Point v) {
                return v.x>248 && v.y<95;
            });
            if(end==path.end()) continue;
            Point span=*end-*start;
            Point shoulder=*start+Point{span.x*.64,span.y*.28};
            auto at=path.erase(start+1,end);
            path.insert(at,shoulder);
            return;
        }
        throw std::runtime_error("Missing return of the crown");
    }
    static void arc(Loop& dome,Point a,Point b,Point c,Point d){
        for(int j=1;j<=8;j++) {
            double t=j/8.,u=1.-t;
            dome.push_back(a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t));
        }
    }

    static void continueCrown(Pose& pose) {
        // At the apex the crown is cut off by the aperture. A straight
        // closing segment would slide back into the picture as a flat lid.
        // Continue the terminal curvature outside the photographed field.
        auto& ink=pose.ink;
        ink.erase(std::remove_if(ink.begin(),ink.end(),[](const Loop& path) {
            return std::all_of(path.begin(),path.end(),[](Point p){return p.y<5;});
        }),ink.end());
        for(auto& path:pose.surface) {
            if(path.size()<35) continue;
            for(size_t i=0;i<path.size();i++) {
                Point a=path[i], b=path[(i+1)%path.size()];
                double chord=a.x-b.x;
                if(a.y>=.5 || b.y>=.5 || chord<26.) continue;
                double rise=chord*chord/145.;
                Loop arc;
                for(int j=1;j<8;j++) {
                    double t=j/8.;
                    Point p=mix(a,b,t);
                    p.y-=4.*t*(1.-t)*rise;
                    arc.push_back(p);
                }
                path.insert(path.begin()+i+1,arc.begin(),arc.end());
                return;
            }
        }
    }

    static void turningArch(Pose& pose) {
        for(auto& path:pose.surface) {
            if(path.size()<50) continue;
            auto top=std::min_element(path.begin(),path.end(),[](Point a,Point b){return a.y<b.y;});
            if(top->y>=104.) continue;
            std::rotate(path.begin(),top,path.end());
            auto left=std::find_if(path.begin(),path.end(),[](Point p){return p.y>=116;});
            auto right=std::find_if(path.rbegin(),path.rend(),[](Point p){return p.y>=115;});
            if(left==path.end() || right==path.rend() || left>=right.base())
                throw std::runtime_error("Turning temples not found");
            Loop clean(left,right.base());
            Point apex{263.1,93.65};
            arc(clean, clean.back(),{289.9,99.4},{278.6,93.65},apex);
            arc(clean,apex,{246.6,93.65},{236.9,101.5},clean.front());
            clean.pop_back();
            path.swap(clean);
            return;
        }
        throw std::runtime_error("Missing turning crown");
    }

    // The 25 held exposures resolve a shallow arch between the temples.
    // Fit its inside edge from the ink trough, which still reads against
    // the bright rail when the top of the dome is washed out.
    static void heldArch(Pose& pose) {
        for(auto& path:pose.surface) {
            if(path.size()<30) continue;
            auto top=std::min_element(path.begin(),path.end(),[](Point a,Point b){return a.y<b.y;});
            if(top->y>107 || top->x<260 || top->x>282) continue;
            std::rotate(path.begin(),top,path.end());
            auto left=std::find_if(path.begin(),path.end(),[](Point p){return p.x<246 && p.y>=123;});
            auto right=std::find_if(path.rbegin(),path.rend(),[](Point p){return p.x>296 && p.y>=122;});
            if(left==path.end() || right==path.rend() || left>=right.base())
                throw std::runtime_error("Held temples not found");
            Loop dome(left,right.base());
            Point apex{271.,104.8};
            arc(dome,dome.back(),{295.1,109.3},{284.8,104.8},apex);
            arc(dome,apex,{257.6,104.8},{246.2,110.5},dome.front());
            dome.pop_back();
            path.swap(dome);
            return;
        }
        throw std::runtime_error("Missing held crown");
    }

    // In side view, the three toes overlap. Where they meet the ground
    // the source shows a dim upper lobe above a thin illuminated tread.
    static void tread(Pose& pose) {
        auto& shapes=pose.surface;
        auto& guide=pose.tread;
        switch(pose.drawing) {
        case 2766: guide={110.0,306.45,14.9,6.8};break;
        case 2767: guide={119.9,306.82,15.3,6.7};break;
        case 2768: guide={132.5,306.95,14.4,7.1};break;
        case 2782: guide={109.6,306.65,14.9,7.3};break;
        case 2783: guide={119.4,306.62,15.8,6.9};break;
        case 2784: guide={132.2,306.32,14.5,6.6};break;
        default:return;
        }
        const double x=guide[0],y=guide[1],w=guide[2],h=guide[3];
        shapes.erase(std::remove_if(shapes.begin(),shapes.end(),[=](const Loop& path) {
            return std::all_of(path.begin(),path.end(),[=](Point p) {
                return p.x<x+w+.95 && p.y>y-2.3;
            });
        }),shapes.end());
        Loop pad={{x,y+.87*h},{x+.08*w,y+.55*h},{x+.34*w,y+.13*h},
                  {x+.59*w,y},{x+.93*w,y+.11*h},{x+w,y+.38*h},
                  {x+w,y+.82*h},{x+.86*w,y+h},{x+.32*w,y+h}};
        shapes.push_back(pad);
    }

    static void gestures(Pose& pose) {
        auto& shapes=pose.surface;
        if(pose.drawing==2833) {
            // A narrow edge of the marker remains behind the opening hand.
            shapes.erase(std::remove_if(shapes.begin(),shapes.end(),[](const Loop& path) {
                return std::all_of(path.begin(),path.end(),[](Point p) {
                    return p.x<179 && p.y>142 && p.y<150;
                });
            }),shapes.end());
        }
        if(pose.drawing==2858) {
            // The free thumb turns out before the far fingertips straighten.
            for(auto& path:shapes) for(auto& p:path) {
                double thumb=window(p.x,201.,205.,208.,210.)*window(p.y,147.,153.,156.,160.);
                p.x+=.45*thumb;
                p.y-=.82*thumb;
            }
        }
    }

    std::array<Pose, last-first+1> poses{};
    std::array<Keyframe, last-first+1> keys{};
    Score(Measurements& data) {
        int count = data.number(116,116);
        for (int i=0;i<count;i++) {
            int drawing=data.number(first,last);
            auto& p=poses[drawing-first];
            p.drawing=drawing;
            for(auto& mark:p.pins) mark = data.point();
            // The annotation follows the screen roles (lift, then support).
            // When the opposite thigh comes to the front these roles exchange.
            // Keep physical leg identity through the heel roll and the return.
            if(drawing>=2926 && drawing<=2957) {
                for(int j=0;j<3;j++) std::swap(p.pins[KneeA+j],p.pins[KneeB+j]);
            }
            p.surface = data.curves();
            p.ink = data.curves();
            p.accents = data.curves();
            if(drawing==2956) crown(p);
            if(drawing==2861) heldArch(p);
            if(drawing==2886) turningArch(p);
            if(drawing>=2916) continueCrown(p);
            gestures(p);
            tread(p);
            if(drawing==2886) {
                // The dark strip between chin and upper arm is the set.
                auto& marks=p.ink;
                for(auto& loop:marks) for(Point& q:loop) q.y=std::min(160.,q.y);
                marks.erase(std::remove_if(marks.begin(),marks.end(),[](const Loop& path) {
                    return std::all_of(path.begin(),path.end(),[](Point v){return v.y>=160.;});
                }),marks.end());
            }
        }
        for(int n=first;n<=last;n++) {
            data.number(n,n);
            auto& key = keys[n-first];
            key.id = data.number(first,last);
            key.registration = data.point();
            key.pan = data.point();
            if (poses[key.id-first].surface.empty()) throw std::runtime_error("Missing pose");
        }
    }
    const Keyframe& key(int n) const {return keys[std::clamp(n,first,last)-first];}
    const Pose& pose(int n) const {return poses[key(n).id-first];}
    Point position(int n,int i) const {
        return i==Count ? key(n).pan : pose(n).pins[i]+key(n).registration;
    }
    Point sample(int n, double t, int i) const {
        if (!t) return position(n,i);
        auto mark = [&](int j) {
            Point p=position(j,i);
            return Mark{double(j),p.x,p.y};
        };
        return motion(n+t, {mark(n-1),mark(n),mark(n+1),mark(n+2)});
    }
};
} // namespace stride
