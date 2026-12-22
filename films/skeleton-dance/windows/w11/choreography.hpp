#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace assignment {
using namespace playphraseme;
constexpr int firstDrawing = 2554, afterDrawing = 2758;

enum Joint {
    dome, chin, collar, sternum, pelvis,
    shoulderA, elbowA, wristA, fingerA,
    shoulderB, elbowB, wristB, fingerB,
    hipA, kneeA, ankleA, toeA,
    hipB, kneeB, ankleB, toeB, jointCount
};
using Body = std::array<Point,jointCount>;
using Loop = std::vector<Point>;

struct Sketch {
    Body joints;
    std::vector<Loop> contours,ink,shadow;
};
struct Exposure {
    int drawing;
    Point camera;
    Body body;
};

inline double dot2(Point p,Point q) {return p.x*q.x+p.y*q.y;}
inline double squared(Point p) {return dot2(p,p);}
inline double length(Point p) {return std::sqrt(squared(p));}

class Score {
    std::map<int,Sketch> poses;
    std::array<Exposure,afterDrawing-firstDrawing+1> exposures;

    static std::string input() {
        const char* path=std::getenv("PLAYPHRASEME_W11_CURVES");
        if (!path || !*path)
            throw std::runtime_error("Set PLAYPHRASEME_W11_CURVES to the private w11 survey");
        std::ifstream stream(path,std::ios::binary);
        if(!stream)throw std::runtime_error("Cannot open the private w11 drawing curves");
        std::ostringstream data;
        data<<stream.rdbuf();
        auto text=data.str();
        std::uint64_t check=14695981039346656037ull;
        for (unsigned char x:text) check=(check ^ x)*1099511628211ull;
        if (check!=0x7305ecc91219b51eull) throw std::runtime_error("Rebuild the w11 survey from the pinned packet");
        return text;
    }
public:
    Score() {
        std::istringstream in(input());
        in.exceptions(std::ios::badbit|std::ios::failbit);
        std::string version;
        int count;
        in>>version>>count;
        if(version!="w11-v3" || count!=103)throw std::runtime_error("Wrong w11 drawing edition");
        while(count--) {
            int k,n,inks,shadows;in>>k>>n>>inks>>shadows;
            auto& sketch=poses[k];
            for(auto& p:sketch.joints)in>>p.x>>p.y;
            sketch.contours.resize(n);
            sketch.ink.resize(inks);
            sketch.shadow.resize(shadows);
            for(auto* rows:{&sketch.contours,&sketch.ink,&sketch.shadow})for(auto& path:*rows) {
                int size;in>>size;
                path.resize(size);
                for(auto& p:path) {
                    int x,y;in>>x>>y;
                    p={x/48.,y/48.};
                }
            }
        }
        for(int n=firstDrawing;n<=afterDrawing;++n) {
            auto& row=exposures[n-firstDrawing];
            int slot,x,y,u,v;
            in>>slot>>row.drawing>>x>>y>>u>>v;
            if(slot!=n)throw std::runtime_error("Gap in w11 survey");
            row.camera={x/1024.,y/1024.};
            row.body=poses.at(row.drawing).joints;
            for(auto& p:row.body)p=p+Point{u/1024.,v/1024.};
        }
    }
    const Exposure& at(int n) const {
        return exposures[std::clamp(n,firstDrawing,afterDrawing)-firstDrawing];
    }
    const Sketch& get(int n) const { return poses.at(at(n).drawing); }
};

// A signed tilt is carried about each local pivot. The axes are read
// separately even when a raised knee projects in front of the other shin.
struct Bone {
    Joint root,tip;
    double reach;
};
constexpr std::array<Bone,21> chains{{
    {dome,chin,22.}, {chin,collar,9.}, {collar,sternum,20.}, {sternum,pelvis,12.}, {pelvis,pelvis,17.},
    {collar,shoulderA,6.}, {shoulderA,elbowA,5.}, {elbowA,wristA,5.}, {wristA,fingerA,13.},
    {collar,shoulderB,6.}, {shoulderB,elbowB,5.}, {elbowB,wristB,5.}, {wristB,fingerB,13.},
    {pelvis,hipA,8.}, {hipA,kneeA,6.}, {kneeA,ankleA,6.}, {ankleA,toeA,9.},
    {pelvis,hipB,8.}, {hipB,kneeB,6.}, {kneeB,ankleB,6.}, {ankleB,toeB,9.}
}};

inline double along(Point p,Point axis) {
    return unit(dot2(p,axis)/std::max(.0001,squared(axis)));
}
inline double interpolate(double prev,double a,double b,double next,double u) {
    return track(1+u,{{0,prev},{1,a},{2,b},{3,next}});
}

// The negative measures the endpoints. Staggered actions between them
// use the horizontal pan as the support frame and gravity as a constraint.
struct Action {
    const Sketch& base;
    int exposure;
    int key;
    Body body;
    Point camera;
    bool atKey;
    static int side(const Cue& cue) {
        // The high knee masks the hip as it comes forward at 2700.
        // Take the foreshortened pose only at this isolated crossing.
        if(cue.drawing==2699)return cue.drawing;
        if(cue.drawing==2700)return cue.drawing+(cue.phase()>0.);
        return cue.drawing+(cue.phase()>.5);
    }
    explicit Action(const Score& score,const Cue& cue)
        :base(score.get(side(cue))),
         exposure(cue.drawing),
         key(score.at(side(cue)).drawing) {
        int n=cue.drawing;
        double t=cue.phase();
        const auto& p=score.at(n-1);
        const auto& a=score.at(n);
        const auto& b=score.at(n+1);
        const auto& q=score.at(n+2);
        atKey=t==0 || (a.drawing==b.drawing && squared(a.camera-b.camera)<1e-8);
        if(atKey) {
            body=a.body;
            camera=a.camera;
            return;
        }
        // The pan often advances on alternate exposures. Do not spread
        // the travelled distance over a preceding held drawing.
        camera=mix(a.camera,b.camera,t);
        double airborne=window(n+t,2580.,2581.,2588.,2590.)+window(n+t,2699.,2700.,2730.,2732.);
        for(int j=0;j<jointCount;++j) {
            Point l=p.body[j],x=a.body[j],y=b.body[j],r=q.body[j];
            auto step=[&](double u){
                return Point{interpolate(l.x,x.x,y.x,r.x,u),interpolate(l.y,x.y,y.y,r.y,u)};
            };
            bool toes=j==toeA||j==toeB;
            bool foot=toes||j==ankleA||j==ankleB;
            bool gripping=j==fingerA||j==fingerB||j==wristA||j==wristB;
            double u=t;
            // Distal bones follow the acceleration of the elbow or knee.
            // This term vanishes at an anchor or when the end is still.
            if(gripping||foot) {
                double lag=gripping?.23:(toes?.16:.09);
                u-=t*(1.-t)*lag*range(length(y-x),6.,37.);
            }
            Point target=mix(mix(x,y,u),step(u),.55);
            bool planted=foot&&x.y>=302.&&y.y>=302.;
            bool onCrown=n>=2557&&n<2559&&j==dome;
            if(planted||onCrown) {
                // Ease the residual pivot only. The ground displacement
                // itself is identical to that of every weed on the lawn.
                target=camera+mix(x-a.camera,y-b.camera,ease(t));
            } else if (airborne>0 && !gripping) {
                target.y-=airborne*4.2*t*(1.-t);
            }
            body[j]=target;
        }
        if(n==2580) {
            // The palms flip from dangling to curled above the arms
            // during take-off. Keep the fingers on their respective
            // wrists as the elbows lift through the turn.
            for(int wrist:{wristA,wristB}) {
                int elbow=wrist-1,tip=wrist+1;
                if(t>.5)
                    body[wrist]=body[elbow]+(base.joints[wrist]-base.joints[elbow]);
                body[tip]=body[wrist]+(base.joints[tip]-base.joints[wrist]);
            }
        }
        // The exposed tip changes sides at a pivot. A line between a
        // heel and a toe would drag all the phalanges through the ankle.
        // When the foot turns end-on, carry the fan from the visible
        // drawing with the planted ankle until the other side opens.
        for(int ankle:{ankleA,ankleB}) {
            int tip=ankle+1;
            if(a.body[ankle].y<300 || b.body[ankle].y<300)continue;
            Point left=a.body[tip]-a.body[ankle],right=b.body[tip]-b.body[ankle];
            if(dot2(left,right)<0 || std::min(length(left),length(right))<14)
                body[tip]=body[ankle]+(base.joints[tip]-base.joints[ankle]);
        }
    }
};

struct JointTransform {
    Point a,b,shift,change,tangent,perpendicular;
    double radius;
    JointTransform(const Body& initial,const Body& pose,Bone bone)
        :a(initial[bone.root]),b(initial[bone.tip]-a),
         shift(pose[bone.root]-a),change(pose[bone.tip]-pose[bone.root]-b),radius(bone.reach) {
        double size=length(b);
        tangent=size>2?b*(1./size):Point{1,0};
        perpendicular=normal(tangent);
    }
    // Decompose the point into a transverse offset and an axial reach.
    // A knob at the end of a shortening bone keeps its transverse width.
    Point carry(Point p,double u) const {
        Point before=a+b*u;
        if (squared(b)<4||squared(b+change)<4)return p+shift+change*u;
        Point side=normal(b+change),dir={side.y,-side.x};
        return before+shift+change*u+dir*dot2(p-before,tangent)+side*dot2(p-before,perpendicular);
    }
};

class Articulation {
    const Action& pose;
    // An airborne knee can approach the opposite heel on a single
    // exposure. Keep the phalanges in the coordinate system of their
    // own ankle all the way through the next opening of the legs.
    int highStep(Point p) const {
        double x=p.x,y=p.y;
        switch (pose.key) {
            case 2700:
                if(y>214 && x<220 && y<275 && (x<204 || y<242))return hipA;
                if(y>248 || (y>216 && x>232))return hipB;
                break;
            case 2701:
                if(y>181 && x<196)return hipA;
                if(y>224 && y<256 && x<211)return hipA;
                if(y>232 || (y>217 && x>237))return hipB;
                break;
            case 2702:
                if(y>238)return (x<212 || (y>269 && x<233) || (y>268 && x<217))?hipA:hipB;
                if(y>207 && (x<209||x>233))return x<218?hipA:hipB;
                break;
            case 2703:
                if(x>248 && y>177)return hipB;
                if(y>218 && y<258 && x>235)return hipB;
                if(y>231 || (y>219 && x<207))return hipA;
                break;
            case 2704:
                if(y>223 || (y>206 && (x<209||x>237)))return x<223?hipA:hipB;
                break;
            case 2730:
                if(y>215 || (y>201 && (x<209||x>251)))return x<226?hipA:hipB;
                break;
            case 2731:
                if(y>207 && x<230)return hipA;
                if(y>193 && x>261)return hipB;
                break;
        }
        return -1;
    }
    Point step(Point p,int which) const {
        int first=which==hipA?14:18;
        const auto& base=pose.base.joints;
        // Pin the axis to the two measured ends. Shorten smoothly up
        // to the knee, turn about the ankle, then carry the toe fan
        // together with its heel rather than stretching the digits.
        Point out{};
        double sum=0;
        for(int i=first;i<first+3;++i) {
            const auto& bone=axes[i];
            double u=along(p-bone.a,bone.b);
            double distance=squared(p-bone.a-bone.b*u);
            if(i==first+2 && squared(p-base[which+2])<13*13)distance*=.51;
            double w=1./(1.+distance/23.);
            w=w*w;
            out=out+bone.carry(p,u)*w;
            sum+=w;
        }
        return out*(1./sum);
    }
    Point backbone(Point p) const {
        const Body& a=pose.base.joints;
        Point centre=pose.body[sternum]-a[sternum];
        Point pelvisMotion=pose.body[pelvis]-a[pelvis];
        Point head=pose.body[dome]-a[dome];
        double distance=length(p-a[dome]);
        if (pose.key>=2558 && pose.key<=2574)
            return mix(centre,head,1.-range(distance,18.,65.));
        double neck=along(p-a[sternum],a[dome]-a[sternum]);
        double spine=along(p-a[sternum],a[pelvis]-a[sternum]);
        return mix(mix(centre,pelvisMotion,spine),head,neck);
    }
    std::vector<JointTransform> axes;
public:
    explicit Articulation(const Action& a):pose(a) {
        for(auto bone:chains)axes.emplace_back(a.base.joints,a.body,bone);
    }
    Loop animate(const Loop& shape) const {
        // Resolve an isolated piece only once, even when one tip passes
        // beyond the dividing line used for the connected upper limbs.
        size_t left=0,right=0;
        for(auto p:shape){
            int leg=highStep(p);
            left+=leg==hipA;right+=leg==hipB;
        }
        int owner=left*5>4*shape.size()?hipA:right*5>4*shape.size()?hipB:-1;
        Loop moved;
        moved.reserve(shape.size());
        for(auto p:shape)moved.push_back(carry(p,owner));
        return moved;
    }
    Point carry(Point p,int owner) const {
        if (pose.atKey)return p+(pose.body[dome]-pose.base.joints[dome]);
        auto& base=pose.base.joints;
        int limb=owner<0?highStep(p):owner;
        if(limb>=0)return step(p,limb);
        Point trunk=backbone(p);
        Point drift=pose.body[dome]-base[dome];
        // Treat the face as one engraving. A passing wrist does not
        // govern a socket, nor does a cheek pull the end of an elbow.
        double face=length(p-base[dome]);
        double jaw=length(p-base[chin]);
        double solid=1.-range(std::min(face,jaw+5.),24.,40.);
        if(pose.key<2573)solid=1.-range(face,17.,36.);
        if(solid>=.999)return p+drift;
        Point result{};
        double sum=0;
        bool folding=pose.key>=2559&&pose.key<=2576;
        bool rapid=(pose.key>=2699&&pose.key<=2731);
        for(const auto& bone:axes) {
            double u=along(p-bone.a,bone.b);
            double distance=squared(p-bone.a-bone.b*u);
            double radius=bone.radius*.58+(folding?18.:10.);
            double w=1./(1.+distance/(radius*radius));
            w=w*w*w;
            Point shift=bone.carry(p,u)-p;
            // During a crossing limit the shear across the short overlap
            // of two foreshortened segments. The cel remains authoritative
            // at both ends. On a free swing the distal end has full travel.
            double contrast=length(shift-trunk);
            double freedom=range(length(p-base[sternum]),32.,93.);
            double span=folding?8.:(rapid?10.:10.+freedom*21.);
            if(contrast>span)shift=mix(trunk,shift,span/contrast);
            result=result+shift*w;
            sum+=w;
        }
        Point carried=p+mix(result*(1./sum),drift,solid);
        if(pose.key==2597) {
            // In the deepest crouch the nearer knee overlaps the toes.
            // As it rises, the ball of the foot still bears the weight.
            // Keep the two toes on their ankle axis through the push.
            const auto& foot=axes[20];
            double u=along(p-foot.a,foot.b);
            double load=range(u,.28,.58)*range(p.y-base[kneeB].y,4.,9.);
            carried=mix(carried,foot.carry(p,u),load);
        }
        return carried;
    }
};

} // namespace assignment
