#pragma once
#include "book.hpp"

namespace runhome {
using namespace playphraseme;

inline double square(double x) { return x*x; }
inline double length2(Point v) { return v.x*v.x+v.y*v.y; }
inline Point limit(Point v,double radius) {
    return v*(radius/std::sqrt(std::max(square(radius),length2(v))));
}
inline Point rotateBy(Point p,double angle) {
    double a=std::cos(angle),b=std::sin(angle);
    return {a*p.x-b*p.y,b*p.x+a*p.y};
}
inline double turn(Point p,Point q) {
    return std::atan2(p.x*q.y-p.y*q.x, p.x*q.x+p.y*q.y);
}

// Movement stations for the two different strides. A station describes
// a bend and a heel, never a drawn silhouette. The occluding near legs
// need independent controls even when two shoes touch. Coordinates refer
// to the fixed camera gate, including while the ground is moving.
struct Reach { Point bend, heel; };
struct Stride {
    Reach awayFront,nearFront,awayBack,nearBack;
};
inline Stride step(int key) {
    static constexpr Stride stamp[] = {
        {{{80,239},{103,266}},{{135,275},{116,324}},{{271,244},{300,276}},{{345,290},{322,326}}},
        {{{88,242},{101,273}},{{138,271},{123,317}},{{275,242},{302,280}},{{342,275},{325,321}}},
        {{{98,243},{101,282}},{{133,264},{129,309}},{{280,236},{298,281}},{{331,264},{329,314}}},
        {{{103,264},{112,302}},{{155,253},{137,290}},{{286,259},{303,304}},{{358,260},{338,292}}},
        {{{106,277},{117,322}},{{164,234},{135,269}},{{292,280},{310,324}},{{368,239},{338,272}}},
        {{{100,267},{107,314}},{{157,244},{129,280}},{{290,272},{302,316}},{{360,245},{331,283}}},
        {{{93,261},{103,300}},{{156,250},{127,292}},{{285,266},{299,302}},{{351,247},{328,292}}},
        {{{90,250},{97,281}},{{148,259},{133,307}},{{279,254},{304,286}},{{350,263},{329,309}}}
    };
    static constexpr Stride gallop[] = {
        {{{139,243},{103,218}},{{129,240},{93,217}},{{275,228},{306,259}},{{283,213},{252,261}}},
        {{{142,245},{105,231}},{{139,251},{104,256}},{{271,225},{295,273}},{{276,237},{261,286}}},
        {{{146,258},{112,264}},{{144,257},{113,291}},{{269,235},{275,271}},{{282,244},{275,305}}},
        {{{154,268},{128,284}},{{150,257},{126,313}},{{269,253},{287,295}},{{287,276},{287,320}}},
        {{{161,269},{141,305}},{{159,276},{147,323}},{{274,273},{313,302}},{{293,277},{318,328}}},
        {{{165,267},{151,310}},{{162,262},{155,304}},{{291,271},{320,318}},{{288,274},{329,292}}},
        {{{154,259},{124,281}},{{148,243},{184,250}},{{309,264},{332,304}},{{278,262},{321,268}}},
        {{{149,249},{144,261}},{{148,247},{106,247}},{{288,252},{318,279}},{{282,234},{290,269}}}
    };
    if(key>=7437 && key<7445)return stamp[key-7437];
    if(key>=7497 && key<7505)return gallop[key-7497];
    return gallop[key==7494?5:key==7495?6:7];
}

// Each control acts through a finite part of the body. Normalised
// weights keep the two edges of a thin element close together. The
// measured contour owns any change of topology, never a cross-fade.
struct Joint {
    Point place,delta;
    double rx,ry,weight;
    double influence(Point p)const {
        double r=square((p.x-place.x)/rx)+square((p.y-place.y)/ry);
        return weight/square(1.+r);
    }
};

class Gesture {
    const Book& book;
    const Cue cue;
    const int a,b,chosen;
    const double t;
    Point travel,top;
    std::vector<Joint> pins;
    std::vector<Point> heads;
    const Pose& source;
    const Pose& target;
    double angle=0;
    static int choice(const Book& book,Cue cue) {
        return cue.drawing+int(cue.drawing!=7586 && cue.phase()>.5 &&
            book.exposure(cue.drawing).key!=book.exposure(cue.drawing+1).key);
    }
    void pin(Point x,Point y,double rx,double ry,double w=1.) {
        pins.push_back({x,y-x,rx,ry,w});
    }
    void limbs() {
        auto from=step(source.key),to=step(target.key);
        // The pivots are guides. The observed notches, unequal tips and
        // slanted heel dividers travel with their own outlines.
        auto guide=[&](Reach p,Reach q,Point follow,Point last) {
            pin(p.bend,q.bend,29,27);
            pin(p.heel,q.heel,37,19,1.6);
            pin(p.bend+follow,q.bend+follow,27,27);
            pin(p.heel+follow,q.heel+follow,32,19,1.5);
            pin(p.bend+last,q.bend+last,30,26);
            pin(p.heel+last,q.heel+last,34,22,1.45);
        };
        guide(from.awayFront,to.awayFront,{39,-3},{79,-4});
        guide(from.nearFront,to.nearFront,{41,1},{82,-2});
        guide(from.awayBack,to.awayBack,{48,-2},{92,-5});
        guide(from.nearBack,to.nearBack,{47,-1},{88,-3});
    }
    void standing() {
        // A hand can lag behind the head or swing into a different
        // overlap. A local pull from the wrist moves all its fingertips.
        // Measure it separately on either side of the drawn gesture.
        for(size_t j=0;j<std::min(source.wrist.size(),target.wrist.size());++j) {
            Point u=source.wrist[j],v=target.wrist[j];
            if(u.y<=0||v.y<=0)continue;
            bool front=j<2||j>=6;
            double radius=front?14.:10.;
            pin(u,v,radius,radius*1.3,4.);
            Point below{0.,front?14.:10.};
            pin(u+below,v+below,radius,radius,3.);
        }
        for(size_t i=0;i<4;i++) {
            auto h=source.head[i],k=target.head[i];
            auto p=source.hip[i],q=target.hip[i];
            auto front=i==0||i==3;
            double side=i<2?-1.:1.;
            pin(h,k,30,20,2.8);
            pin(p,q,34,22,1.45);
            Point spine=mix(p,h,.53);
            pin(spine,mix(q,k,.53),34,30);
            // Two near and two distant supports. A knee bends about
            // the planted foot until the explicit departure.
            if(a<7341 || (a>=7373&&a<7389)) {
                double sole=a<7341?(front?328.:282.):(front?389.:254.);
                double groundX=a<7341?(front?82.:178.):(front?24.:116.);
                if(side>0)groundX=470.-groundX;
                double kneeY=.5*(sole+p.y);
                auto flex=[&](Point pelvis) {
                    return (front?19.:14.)+unit((pelvis.y-(front?217.:188.))/24.)*(front?21:19);
                };
                for(double lr:{-1.,1.}){
                    Point heel{groundX+lr*(front?23.:17.),sole};
                    pin(heel,heel,42,18,5);
                    pin({groundX+lr*flex(p),kneeY},
                        {groundX+lr*flex(q),.5*(sole+q.y)},23,21);
                }
            } else {
                pin(p+Point{0,front?64.:48.},q+Point{0,front?64.:48.},32,43);
            }
            if(a<=7308) {
                // In the listening gesture the outside wrist folds
                // up first. The other keeps hanging from its shoulder.
                auto wrist=[&](const Pose& pose) {
                    int key=pose.key;
                    Point u=pose.head[i];
                    double lift=key<7255?0.:key==7255?.20:key==7257?.48:key==7259?.74:
                                key==7281?1.:key==7306?.83:key==7307?.49:key==7308?.25:0.;
                    return u+Point{side*(front?1.:.82)*(48-24*lift),
                                   (front?1.:.83)*(74-91*lift)};
                };
                pin(wrist(source),wrist(target),21,24,1.9);
            }
        }
    }
    void vault() {
        // Front shoulders and hind heels are on very different arcs.
        // The skull rail tips over first. The rear feet are pushing
        // right up to the last planted drawing, then trail the spine.
        auto station=[](const Pose& p) {
            auto point=[&](std::initializer_list<Mark> m) { return motion(p.key,m); };
            Point breast=point({{7501,181,227},{7566,179,209},{7568,186,166},
                {7570,193,132},{7572,209,98},{7573,216,81},{7575,184,62},
                {7577,161,42},{7579,128,46},{7581,113,58},{7583,98,96},
                {7585,93,132},{7587,92,174}});
            Point tail=point({{7501,410,210},{7566,411,195},{7569,416,221},
                {7572,416,213},{7575,412,150},{7577,377,100},{7579,366,61},
                {7581,344,21},{7583,295,5},{7585,235,-12},{7587,173,-6}});
            Point toe=point({{7501,412,300},{7566,395,326},{7568,392,312},
                {7570,417,332},{7572,455,328},{7573,475,328},{7575,477,274},
                {7577,469,222},{7579,453,172},{7581,434,128},{7583,416,85},
                {7585,391,43},{7587,342,13}});
            return std::array<Point,3>{breast,tail,toe};
        };
        auto x=station(source),y=station(target);
        if(source.head.size()>=2 && target.head.size()>=2) {
            auto u=source.head[1]-source.head[0],v=target.head[1]-target.head[0];
            angle=turn(u,v)*t;
            pin(source.head[0],target.head[0],34,34,2.5);
            pin(mix(source.head[0],x[0],.42),mix(target.head[0],y[0],.42),32,37);
        }
        for(int j=0;j<3;j++)pin(x[j],y[j],48,44,2);
        pin(mix(x[0],x[1],.48),mix(y[0],y[1],.48),54,44);
        pin(mix(x[1],x[2],.55),mix(y[1],y[2],.55),52,46);
        Point f=normal(x[1]-x[0]),g=normal(y[1]-y[0]);
        pin(x[0]+f*66.,y[0]+g*66.,42,37);
    }
    void cluster() {
        // Rise from the collision, spray apart, lose height, settle,
        // then recover. Small pieces follow their local part of the
        // measured cloud. This makes no claim about concealed links.
        auto bounds=[](const Pose& pose) {
            double l=488,r=0,u=360,d=0;
            for(auto& c:pose.bone)for(auto p:c.knots) {
                l=std::min(l,p.x); r=std::max(r,p.x);
                d=std::max(d,p.y); u=std::min(u,p.y);
            }
            return std::pair<Point,Point>{{.5*(l+r),.5*(u+d)},{r-l,d-u}};
        };
        auto [c0,s0]=bounds(source);
        auto [c1,s1]=bounds(target);
        auto shift=limit(c1-c0,36);
        for(double x:{-.41,0.,.41})for(double y:{-.42,0.,.42}){
            Point p{c0.x+s0.x*x,c0.y+s0.y*y};
            auto local=limit({(s1.x-s0.x)*x,(s1.y-s0.y)*y},26);
            pin(p,p+shift+local,48,50);
        }
    }
public:
    explicit Gesture(const Book& score,Cue sample) :
        book(score),cue(sample),a(cue.drawing),b(a+1),chosen(choice(book,cue)),
        t(chosen==a?cue.phase():1.-cue.phase()),
        travel(mix(book.exposure(a).offset,book.exposure(b).offset,cue.phase())),
        top(mix(book.exposure(a).top,book.exposure(b).top,cue.phase())),
        source(book.pose(chosen)),target(book.pose(chosen==a?b:a)) {
        const auto& p=book.pose(a).head;
        const auto& q=book.pose(b).head;
        for(size_t i=0;i<source.head.size();++i){
            Point h=source.head[i];
            if(i<p.size()&&i<q.size()){
                auto get=[&](int n){
                    const auto& tips=book.pose(n).head;
                    return i<tips.size()?tips[i]:h;
                };
                auto prev=get(a-1),next=get(b+1);
                auto mark=[](double x,Point v){return Mark{x,v.x,v.y};};
                h=motion(cue.phase(),{mark(-1,prev),mark(0,p[i]),mark(1,q[i]),mark(2,next)});
            }
            if(a==7586 && i==3)h.y+=38*cue.phase();
            if(a==7586 && i==2)h.y+=11*cue.phase();
            heads.push_back(h);
        }
        if(!t||source.key==target.key)return;
        if(a<7403) standing();
        else if(a<7432)cluster();
        else if(a<7566) {
            if(a>=7437&&a<7565)limbs();
            auto p0=source.head.front(),q0=target.head.front();
            for(double x:{123.,180.,240.,315.,376.,418.}) {
                double atten=x<210?.93:x<300?.55:.30;
                Point base{x,p0.y+29};
                pin(base,base+(q0-p0)*atten,29,24,2.1);
            }
        } else vault();
    }
    const Pose& key()const{return source;}
    Point shift()const{return travel;}
    const std::vector<Point>& lights()const{return heads;}
    Point point(Point p)const {
        auto q=articulate(p);
        return q+top*(1.-range(q.y,144.,222.));
    }
private:
    Point articulate(Point p)const {
        if(!t||source.key==target.key)return p;
        Point v{};
        double sum=.00002;
        for(const auto& j:pins){
            double w=j.influence(p);
            sum+=w; v=v+j.delta*w;
        }
        Point result=p+v*(t/sum);
        if(heads.empty())return result;
        double shortest=1e9;
        size_t nearest=0;
        for(size_t j=0;j<heads.size();++j) {
            auto d=p-source.head[j];
            double distance=length2(d);
            if(distance<shortest){shortest=distance;nearest=j;}
        }
        Point local=source.head[nearest];
        // Treat the whole eye, teeth and jaw as one moving surface.
        double coupling=1.-range(shortest,22.*22,43.*43);
        return mix(result,heads[nearest]+rotateBy(p-local,angle),coupling);
    }
};
} // namespace runhome
