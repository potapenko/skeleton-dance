#pragma once
#include "motion.hpp"

namespace laugh {
// Work on the camera grid through the last stroke. The edge of the lens is
// not a pen line. Put clipped endpoints beyond the camera before easing.
inline Point offscreen(Point original,Point p){
    if(original.x<.6)p.x=std::min(-3.,p.x);
    if(original.x>487.4)p.x=std::max(491.,p.x);
    if(original.y<.6)p.y=std::min(-3.,p.y);
    if(original.y>359.4)p.y=std::max(363.,p.y);
    return p;
}
inline Point handle(Point a,Point b,Point c,double lengthToEnd) {
    Point p=b-a,q=c-b;
    double la=length(p),lb=length(q);
    if(la<.001||lb<.001)return {0.,0.};
    Point across=p*(1./la)+q*(1./lb);
    double angle=dot(p,q)/(la*lb);
    // Preserve a sudden change of direction at a finger root or cusp.
    double size=std::min(lengthToEnd,2.*std::min(la,lb))*.3333;
    return across*(size*range(angle,-.05,.66)/std::max(.001,length(across)));
}
inline void outline(cairo_t* ctx,const Curve& knots) {
    const int n=int(knots.size());
    cairo_move_to(ctx,knots[0].x,knots[0].y);
    for(int i=0;i<n;++i) {
        Point p=knots[(i+n-1)%n],a=knots[i],b=knots[(i+1)%n],q=knots[(i+2)%n];
        double len=length(b-a);
        Point s=a+handle(p,a,b,len), e=b-handle(a,b,q,len);
        cairo_curve_to(ctx,s.x,s.y,e.x,e.y,b.x,b.y);
    }
    cairo_close_path(ctx);
}

struct MarkedPath {
    Part part;
    Bounds bounds;
    double overlap=0.;
    std::vector<Curve> lines;
    explicit MarkedPath(const Stroke& stroke,const Motion& motion):part(role(stroke.name)) {
        // Continue the reverse face just under its own pale rim. The line
        // above the left rib on the turn also slips behind the shoulder.
        if(motion.a.key.id==5925&&stroke.name=="back-3")overlap=3.2;
        if(motion.a.key.id==5925&&stroke.name=="back-4")overlap=1.+11.*motion.u;
        if(motion.a.key.id==5926&&stroke.name=="back-3")overlap=1.8;
        // The arc on 5924 disappears under the lower rim of the chin.
        // Two small corners of the right rib on 5927 end under its
        // own pen line. The lower openings in the cage stay open.
        if(motion.a.key.id==5924&&stroke.name=="back-2")overlap=2.1;
        if(motion.a.key.id==5927&&(stroke.name=="back-2"||stroke.name=="back-4"))overlap=1.7;
        for(const auto& loop:stroke.lines) {
            Curve line;
            line.reserve(loop.size());
            for(Point v:loop)line.push_back(offscreen(v,motion.place(stroke,v)));
            if(lines.empty())bounds.add(line);
            lines.push_back(std::move(line));
        }
    }
    void path(cairo_t* ctx)const{for(const auto& line:lines)outline(ctx,line);}
    void refit(){
        bounds=Bounds{};
        bounds.add(lines.front());
    }
};

struct ExposureDrawing {
    std::array<std::vector<MarkedPath>,Count> parts;
    std::array<Bounds,Count> region{};
    Curve chestReturn,betweenRows;
    struct Join { Part type; Point a,b; double diameter; };
    std::vector<Join> cover;
    bool kneeBehind=false;
    static Point section(const MarkedPath& p,double y,int side=0) {
        auto& q=p.lines.front();
        double lo=500,hi=-1.;
        for(std::size_t i=0;i<q.size();++i){
            Point a=q[i],b=q[(i+1)%q.size()];
            if((a.y<y)==(b.y<y))continue;
            double x=lerp(a.x,b.x,(y-a.y)/(b.y-a.y));
            lo=std::min(lo,x);hi=std::max(hi,x);
        }
        if(lo>hi)return {p.bounds.middle().x,y};
        return {side<0?lo+1.:side>0?hi-1.:(lo+hi)/2,y};
    }
    static Point alongArc(const MarkedPath& p,double x){
        const auto& q=p.lines.front();
        double lo=500,hi=-1.;
        for(std::size_t j=0;j<q.size();++j){
            Point a=q[j],b=q[(j+1)%q.size()];
            if((a.x<x)==(b.x<x))continue;
            double y=lerp(a.y,b.y,(x-a.x)/(b.x-a.x));
            lo=std::min(lo,y);hi=std::max(hi,y);
        }
        return {x,lo>hi?p.bounds.middle().y:(lo+hi)*.5};
    }
    void shoulders(const Motion& m){
        // The upper arch crosses *behind* the collar. The dark back of
        // the chest is exposed under it, and remains behind the front
        // edge of the jaw. Follow those boundaries even where one of the
        // lower rib fragments goes out of shot on the next drawing.
        int id=m.a.key.id;
        if(id==5916&&m.u){
            // The chin and the brow share an outline, but the tucked
            // ends of the two rib arcs still pass behind the same chin.
            auto mouth=region[Mouth];
            double l=mouth.l-8.,r=mouth.r+8.,b=region[Crown].b;
            chestReturn={{l+4.,b-21.},{r-4.,b-21.},{r,b-14.},
                         {r,b-2.},{mouth.middle().x,b+2.},{l,b-2.},{l,b-14.}};
            return;
        }
        if(id<=5912||id==5976){
            // The upper edge of the chest remains behind the turning
            // chin when its lower rim rises past a short rib.
            auto jaw=region[Jaw];
            if(!jaw.valid()){
                jaw=region[Mouth];
                jaw.b=region[Crown].b;
            }
            // Keep the top of each measured rib behind its own rail.
            // The two small openings under the cage come particularly
            // close to the chin on the raised step.
            bool turning=id==5910;
            double side=id<=5904||turning?5.:2.;
            double l=jaw.l-side,r=jaw.r+side,b=jaw.b;
            double t=std::max(region[Ribs].t+1.5,b-(turning?28.:18.));
            double depth=id==5896&&m.u?6.1:3.6;
            if(id==5907&&m.u)depth=7.4;
            if(id==5908||id==5909){
                depth=id==5908&&m.b.key.id==5907&&m.u?4.5:2.1;
                if(id==5909&&m.b.key.id==5910&&m.u)depth=8.;
            }
            if(id>=5910&&id<=5912&&m.u)depth=std::min(10.,m.u*28.);
            if(id==5895||id==5904)depth=6.7;
            // Begin the return within the lower cheek, including when
            // the left rib lifts under the shoulder on the loaded step.
            chestReturn={{l+(id==5911?6.:3.),t},{r-3.,t},{r,t+4.},{r,b-1.},{r-3.,b+depth*.72},
                         {jaw.middle().x,b+depth},{l+3.,b+depth*.72},{l,b-1.},{l,t+4.}};
            return;
        }
        bool arriving=m.a.key.id==5928&&m.b.close()&&m.u>0.;
        if(!m.a.close()&&!arriving)return;
        const auto& left=parts[Ribs].at(arriving?3:0);
        const auto& right=arriving?parts[RightArm].front():parts[Ribs].at(1);
        auto interior=[&](const MarkedPath& arc,double t){
            auto b=arc.bounds;
            return alongArc(arc,lerp(b.l+1.,b.r-1.,t));
        };
        double last=arriving?.23:1.;
        for(int i=0;i<=10;++i)chestReturn.push_back(interior(left,i/10.));
        for(int i=0;i<=10;++i)chestReturn.push_back(interior(right,i/10.*last));
        // Descend on the hidden side of the shoulder, clear of the sky
        // outside either arm. The open edge is below the camera stop.
        auto edge=[&](const MarkedPath& arc,Part arm,double outer,double foot){
            Point p=interior(arc,outer);
            const auto& limb=parts[arm].front();
            p.x=std::clamp(p.x,limb.bounds.l+.8,limb.bounds.r-.8);
            auto under=alongArc(limb,p.x);
            Point base=alongArc(limb,interior(arc,foot).x);
            return std::array<Point,3>{under,base,Point{base.x,364.}};
        };
        auto l=edge(left,LeftArm,0.,.47);
        auto r=edge(right,RightArm,last,.47*last);
        chestReturn.insert(chestReturn.end(),r.begin(),r.end());
        chestReturn.insert(chestReturn.end(),l.rbegin(),l.rend());
    }
    void fitEnd(Part shaft,Part support,double reach,double radius){
        // A rotating shaft and a turning socket use different coordinate
        // frames. Where they meet, keep the ink-width separation of the two
        // light faces. Leave the far joint and the planted end in place.
        double best=reach;
        Point from{},to{};
        auto find=[&](Point p,const Curve& loop,bool reverse){
            for(std::size_t i=0;i<loop.size();++i){
                Point l=loop[i],r=loop[(i+1)%loop.size()];
                Point q=mix(l,r,unit(fraction(p,l,r)));
                double d=length(q-p);
                if(d<best){from=reverse?q:p;to=reverse?p:q;best=d;}
            }
        };
        for(const auto& piece:parts[shaft])for(const auto& joint:parts[support]){
            const auto& a=piece.lines.front();
            const auto& b=joint.lines.front();
            for(auto v:a)find(v,b,false);
            for(auto w:b)find(w,a,true);
        }
        if(best<=2.05||best>=reach)return;
        Point offset=(to-from)*(1.-1.6/best);
        for(auto& piece:parts[shaft]){
            for(auto& loop:piece.lines)for(auto& p:loop)
                p=p+offset*(1.-range(length(p-from),radius*.32,radius));
            piece.refit();
        }
    }
    void support(const Motion& m){
        if(!m.u||m.a.scattered()||m.b.scattered())return;
        if(m.a.bounds[Hip].valid()&&m.b.bounds[Hip].valid()){
            for(Part side:{LeftLeg,RightLeg}){
                if(m.b.bounds[side].valid())fitEnd(side,Hip,13.,34.);
            }
            // In the extreme close view the last fragment of the pelvic
            // arch is at the frame line. It is not a vertebral attachment.
            if(m.a.key.id!=5918&&m.b.key.id!=5918)
                fitEnd(Spine,Hip,10.,std::clamp(region[Spine].height()*.8,10.,26.));
        }
        if(m.a.key.id<=5912||m.a.key.id==5976){
            if(m.a.striding()&&m.b.striding()){
                fitEnd(parts[LeftCollar].empty()?LeftArm:LeftCollar,Crown,10.,18.);
                fitEnd(parts[RightCollar].empty()?RightArm:RightCollar,Crown,10.,18.);
            }
            fitEnd(LeftArm,LeftCollar,8.,23.);
            fitEnd(RightArm,RightCollar,8.,23.);
        }
        if(m.a.key.id<=5904||(!m.a.striding()&&m.a.key.id>=6087)){
            fitEnd(LeftArm,LeftHand,6.,19.);
            fitEnd(RightArm,RightHand,6.,19.);
        }
    }
    void crossing(const Motion& m){
        int key=m.a.key.id;
        kneeBehind=key==5911||key==5912;
        if(m.u==0.)return;
        auto connect=[&](Part p,Point a,Point b,double width){
            double d=length(b-a);
            if(d>.75&&d<46.)cover.push_back({p,a,b,width});
        };
        // Intersections hidden on a photographed key can open during
        // travel. Follow the two visible cut ends under the nearer thigh.
        if(key==5907||key==5908||key==5913||key==5914){
            Part p=key<5913?RightArm:LeftArm;
            const auto& pieces=parts[p];
            std::size_t i=key==5914?1:0;
            auto& upper=pieces.at(i);
            auto& lower=pieces.at(i+1);
            connect(p,section(upper,upper.bounds.b-2),section(lower,lower.bounds.t+2),
                    key<5913?6.1:8.4);
        }
        if(key==5906||key==5976||key==5909||key==5910){
            const auto& arm=parts[RightArm].back();
            Point end=mix(m.a.wrist(true),m.b.wrist(true),m.u)+m.shift;
            connect(RightArm,section(arm,arm.bounds.b-3),end+Point{0.,3.},6.);
        }
        if(kneeBehind){
            const auto& thigh=parts[LeftLeg].front().bounds;
            const auto& shin=parts[LeftLeg].at(1).bounds;
            auto a=m.a.chain(LeftLeg),b=m.b.chain(LeftLeg);
            auto bend=mix(a.hinge,b.hinge,m.u)+m.shift;
            Point top={thigh.l+3.,thigh.middle().y+thigh.height()*.28};
            Point bottom={shin.l+3.,shin.t+3.};
            connect(LeftLeg,top,bend,7.4);
            connect(LeftLeg,bend,bottom,6.4);
        }
        if(m.a.striding()&&m.b.striding()) {
            for(Part p:{LeftLeg,RightLeg}){
                if(!region[p].valid())continue;
                Part foot=p==LeftLeg?LeftFoot:RightFoot;
                Point heel{},ankle{};
                double best=21.;
                for(auto& segment:parts[p])
                    for(auto& sole:parts[foot])
                        for(Point v:segment.lines.front())if(v.y>region[p].b-11)
                            for(Point q:sole.lines.front())if(length(v-q)<best) {
                                heel=q;ankle=v;best=length(v-q);
                            }
                if(best>2.&&best<21.)connect(p,ankle,heel,6.);
            }
        }
        if(key>=5913&&key<=5932) shoulders();
    }
    void shoulders() {
        // During the rise the collar continues behind the jaw. The
        // shoulder head must also stay fitted to its socket when it is
        // on a separate line from the shaft, notably on drawing 5924.
        for(bool left:{true,false}){
            auto& arm=parts[left?LeftArm:RightArm];
            auto& bone=parts[left?LeftCollar:RightCollar];
            if(arm.empty())continue;
            if(!bone.empty()){
                Point from{},to{};
                double best=18.;
                for(auto p:arm.front().lines.front())for(auto q:bone.front().lines.front()){
                    if(length(p-q)<best){from=p;to=q;best=length(p-q);}
                }
                if(best>1.9&&best<18.){
                    for(auto& loop:arm.front().lines)for(auto& p:loop){
                        double u=1.-range(length(p-from),20.,68.);
                        p=p+(to-from)*(u*(1.-1./best));
                    }
                    arm.front().refit();
                }
            }
            if(parts[Jaw].empty())continue;
            auto& tip=bone.empty()?arm.front():bone.front();
            double inner=left?tip.bounds.r:tip.bounds.l;
            auto& wall=parts[Jaw].front();
            for(auto& p:tip.lines.front()){
                if(std::abs(p.x-inner)>12.||p.y<wall.bounds.t-12.||p.y>wall.bounds.b-3.)continue;
                double y=std::max(p.y,wall.bounds.t+3.);
                double x=section(wall,y,left?-1:1).x;
                if(left?x>wall.bounds.middle().x:x<wall.bounds.middle().x)continue;
                double goal=left?std::max(x,p.x):std::min(x,p.x);
                if(std::abs(goal-p.x)<22.)
                    p.x=lerp(p.x,goal,1.-range(std::abs(p.x-inner),4.,12.));
            }
            tip.refit();
        }
    }
    ExposureDrawing(const Book& book,const Cue& cue){
        const auto& at=book.sample(cue.drawing);
        if(cue.drawing<5893||cue.drawing>=6277||cue.globalFrame<at.first||
           cue.globalFrame>=at.end||cue.globalFrame!=at.first+cue.step||
           cue.interval!=at.end-at.first)throw std::out_of_range("Laugh outside its exposure");
        const auto& next=book.sample(cue.drawing+1);
        double t=cue.phase();
        bool hold=at.id==next.id||cue.held||t==0.;
        // Shape is held on a doubled exposure. The minute registration
        // offset belongs to its photographed frame, not a new gesture.
        const auto& a=book.pose(cue.drawing),&b=hold?a:book.pose(cue.drawing+1);
        bool flip=!hold&&t>.5;
        Pose source(flip?b:a), target(flip?a:b);
        Motion motion{source,target,hold?0.:flip?1.-t:t,
                      hold?at.offset:mix(at.offset,next.offset,t)};
        auto hidden=[&](Part type){
            if(hold||(type!=LeftFoot&&type!=RightFoot))return false;
            auto old=source.bounds[type], incoming=target.bounds[type];
            return incoming.valid()&&(!old.valid()||(old.b>359&&old.height()<incoming.height()*.55));
        };
        for(const auto& stroke:source.key.strokes){
            auto type=role(stroke.name);
            if(hidden(type))continue;
            auto placement=motion;
            if(type==LeftHand||type==RightHand){
                auto d=type==LeftHand?at.left:at.right;
                auto end=type==LeftHand?next.left:next.right;
                placement.shift=placement.shift+(hold?d:mix(d,end,t));
            }
            auto& curve=parts[type].emplace_back(stroke,placement);
            region[type]=span(region[type],curve.bounds);
        }
        // For a foot entering or leaving, project the complete drawing
        // through the camera edge, retaining its own bone thickness.
        if(!hold){
            Motion returning{target,source,1.-motion.u,motion.shift};
            for(const auto& stroke:target.key.strokes){
                auto type=role(stroke.name);
                if(!hidden(type))continue;
                auto& curve=parts[type].emplace_back(stroke,returning);
                region[type]=span(region[type],curve.bounds);
            }
        }
        crossing(motion);
        support(motion);
        shoulders(motion);
        // The two upper teeth on the left are continuous with the
        // closed face. When they lift, the short corner recess they
        // leave behind lies inside the mouth. Carry the black interior
        // between the two measured rows before drawing their pen edges.
        if(source.key.id==5893&&motion.u&&target.key.find("mouth")){
            auto upper=region[Upper],lower=region[Lower];
            betweenRows={{upper.l+.5,upper.middle().y},{upper.r-.5,upper.middle().y},
                         {lower.r-.5,lower.middle().y},{lower.l+.5,lower.middle().y}};
        }
    }
};

} // namespace laugh
