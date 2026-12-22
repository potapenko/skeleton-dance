#pragma once
#include "rig.hpp"

namespace laugh {

// A shaft follows the line between its two joints. Interpolate in the
// rotating frame so a fast bend does not squeeze out the marrow of a limb.
inline Point swing(Point v,Point a,Point b,Point c,Point d,double u,double width) {
    Point e=b-a, f=d-c;
    if(length(e)<2||length(f)<2)return v+mix(a,b,.5)*(-u)+mix(c,d,.5)*u;
    double along=fraction(v,a,b);
    Point axis=mix(e,f,u);
    Point n=normal(axis);
    double h=dot(v-a,normal(e));
    return mix(a,c,u)+axis*along+n*(h*lerp(1.,width,u));
}

inline double strokeWidth(const Pose& a,const Pose& b) {
    return std::clamp(b.width()/a.width(),.7,1.45);
}

struct Motion {
    const Pose &a, &b;
    // The far side of a crossing is switched as a unit. It is never
    // dissolved onto another silhouette. u is the travel from this key.
    double u;
    Point shift;
    Point along(Point p,Part role) const {
        const Chain &s=a.chain(role), &t=b.chain(role);
        if(!b.bounds[role].valid())return p;
        double scale=strokeWidth(a,b);
        if(a.close()||b.close()||(a.key.id>=5922&&a.key.id<=5928)||
                 (b.key.id>=5922&&b.key.id<=5928)){
            return mix(p,arch(p,a.bounds[role],b.bounds[role]),u);
        }
        bool leg=role==LeftLeg||role==RightLeg;
        if(leg&&(s.hinge.y>360||t.hinge.y>360)){
            return mix(p,arch(p,a.bounds[role],b.bounds[role]),u);
        }
        Point upper=swing(p,s.root,s.hinge,t.root,t.hinge,u,scale);
        Point lower=swing(p,s.lower,s.tip,t.lower,t.tip,u,scale);
        double dist=distanceTo(p,s.root,s.hinge)-distanceTo(p,s.lower,s.tip);
        double w=s.split?(dist>0?1.:0.):range(dist,-6.,6.);
        return mix(upper,lower,w);
    }

    Point face(Point p) const {
        auto loc=[&](const Pose& key){
            auto& nose=key.key.box("nose");
            auto& top=key.bounds[Crown];
            auto& jaw=key.bounds[Jaw];
            auto& row=key.bounds[Lower];
            auto& upper=key.bounds[Upper];
            return std::array<double,6>{top.t,key.eyes.middle().y,nose.b,
                  upper.middle().y,row.middle().y,jaw.b};
        };
        auto l=loc(a),r=loc(b);
        Point q=arch(p,a.bounds[Crown],b.bounds[Crown]);
        // Follow the bridge and the changing vertical aperture, independently
        // of the lower rail. A border which has left the frame stays outside.
        q.y=r[0];
        for(int j=1;j<6;++j) {
            if(l[j]<=l[j-1])continue;
            if(p.y<=l[j]||j==5){
                q.y=lerp(r[j-1],r[j],(p.y-l[j-1])/(l[j]-l[j-1]));
                break;
            }
        }
        return q;
    }

    Point enamel(Point p,bool lower)const {
        const auto& teeth=lower?a.lower:a.upper;
        const auto& next=lower?b.lower:b.upper;
        auto role=lower?Lower:Upper;
        auto start=a.bounds[role],end=b.bounds[role];
        Point target=arch(p,start,end);
        if(teeth.marks.size()<2||next.marks.size()<2)return target;
        auto here=teeth.at(p.x);
        double q=target.x;
        if(teeth.marks.size()==next.marks.size()){
            double old=teeth.byIndex(here.x);
            q=next.byIndex(here.x)+(p.x-old)*end.width()/start.width();
        }
        auto there=next.at(q);
        double scale=std::clamp(there.h/std::max(.1,here.h),.76,1.30);
        return {q,there.y+(p.y-here.y)*scale};
    }

    Point skull(Point p,Part part)const {
        const auto& an=a.key.box("nose");
        const auto& bn=b.key.box("nose");
        if(part==Upper)return enamel(p,false);
        if(part==Lower||part==Facet)return enamel(p,true);
        if(part==Jaw||part==Lining||part==Cheek) {
            auto jaw=arch(p,a.bounds[Jaw],b.bounds[Jaw]);
            auto tooth=enamel(p,true);
            double lo=a.bounds[Lower].t-an.b;
            double weight=range(p.y,an.b,an.b+std::max(1.,lo));
            auto near=face(p);
            // On the inside, the gum and every root share the same map.
            // The rails meet the cheek throughout the opening gesture.
            double margin=std::min(p.x-a.bounds[Lower].l,a.bounds[Lower].r-p.x);
            double toothZone=range(margin,-.05*a.width(),.02*a.width());
            Point target=mix(near,mix(jaw,tooth,toothZone),weight);
            if(part==Cheek||part==Lining){
                double depth=ratio(p.y,an.b,a.bounds[Jaw].b);
                target.x=lerp(near.x,jaw.x,depth);
            }
            if(p.y>an.b&&p.y<a.bounds[Lower].t&&part==Jaw)
                target.y=lerp(bn.b,b.bounds[Lower].t,ratio(p.y,an.b,a.bounds[Lower].t));
            // The bottom outline has a different excursion from the
            // tooth roots when the mouth changes depth during the step.
            // Follow the two measured ends of the jaw at the rim. Leave
            // the divisions at the roots and the cropped close views alone.
            if((part==Jaw||part==Lining)&&a.key.id>=5906&&a.key.id<=5925&&b.key.id<=5926){
                double base=a.bounds[Lower].b;
                double rim=a.bounds[Jaw].b;
                if(rim>base+1.)target.y=lerp(target.y,near.y,range(p.y,base,rim));
            }
            return target;
        }
        auto target=face(p);
        // On a continuous face the outer plate goes all the way to
        // the chin. Applying the upper tooth motion to that lower edge
        // lifts it through the bottom row as the small grin first opens.
        // Keep both rails on the same map as the enclosed aperture.
        if(part==Crown&&!a.key.find("mouth")&&a.upper.marks.size()>1&&b.upper.marks.size()>1){
            double margin=std::min(p.x-a.bounds[Upper].l,a.bounds[Upper].r-p.x);
            double influence=range(margin,-.05*a.width(),.02*a.width());
            influence*=range(p.y,an.middle().y,a.bounds[Upper].t+1.);
            target=mix(target,enamel(p,false),influence);
        }
        return target;
    }
    Point crease(const Stroke& stroke,Point v)const {
        // Pin the line at its intersection with the cheek. Its free inner
        // end rises independently on the open smile. Preserve the width
        // across a stroke even when its projected slope changes abruptly.
        Point plate=skull(v,Crown);
        const auto* next=b.key.find(stroke.name);
        if(!next||!begins(stroke.name,"crease-cheek-"))return plate;
        bool left=stroke.bounds.middle().x<a.key.box("nose").middle().x;
        auto axis=[&](const Bounds& s){
            return std::array<Point,2>{
                Point{left?s.l:s.r,s.b},Point{left?s.r:s.l,s.t}};
        };
        auto l=axis(stroke.bounds),r=axis(next->bounds);
        double progress=unit(fraction(v,l[0],l[1]));
        Point aim=swing(v,l[0],l[1],r[0],r[1],1.,1.);
        return mix(plate,aim,range(progress,0.,.8));
    }
    Point underShoulder(const Stroke& stroke,Point p,Point q)const{
        // At this scale the bright left rib and shoulder are one mark.
        // The shadow follows their motion, including the retreat.
        if(stroke.name=="back-left-return")
            return arch(p,a.bounds[LeftArm],b.bounds[LeftArm]);
        if(b.key.id!=5927)return q;
        if(a.key.id!=5928&&!(a.key.id==5926&&stroke.name=="rib-1"))return q;
        // The near shoulder descends much farther than the rib cage.
        // The cut end of the rib occluded by it must follow the same
        // edge until it emerges. The lower arc keeps its own motion.
        bool left=stroke.bounds.middle().x<a.key.box("nose").middle().x;
        Part side=left?LeftArm:RightArm;
        const auto& arm=a.key.find(left?"left-arm-0":"right-arm-0")->lines.front();
        double limit=-1;
        for(std::size_t i=0;i<arm.size();++i){
            Point u=arm[i],v=arm[(i+1)%arm.size()];
            if((p.x<u.x)==(p.x<v.x))continue;
            limit=std::max(limit,lerp(u.y,v.y,(p.x-u.x)/(v.x-u.x)));
        }
        if(limit<0)limit=left?286.:274.;
        Point attached=arch(p,a.bounds[side],b.bounds[side]);
        return mix(attached,q,range(p.y,limit+5.,limit+61.));
    }
    // A covered portion of a rib or collar can become visible between
    // photographs. Keep its cut end under the moving jaw. Use the two
    // measured edges of that same pose, not a new centre for the actor.
    Point covered(Point p,Point q,Part part)const {
        if(a.key.id<5913||a.key.id>5932||!u)return q;
        const bool chest=part==Ribs||part==Back;
        const bool shoulder=part==LeftArm||part==RightArm||part==LeftCollar||part==RightCollar;
        if(!chest&&!shoulder)return q;
        // On 5916 the outside of the chin is part of the same contour
        // as the brow. Only the opening supplies the inner rail there.
        const bool continuous=a.key.find("mouth")!=nullptr;
        const auto& rail=*a.key.find(continuous?"mouth":"lining");
        if(p.y<rail.bounds.t-4||p.x<rail.bounds.l-15||p.x>rail.bounds.r+15)return q;
        if(chest&&p.y>a.bounds[Jaw].middle().y){
            const auto& contour=a.key.find(continuous?"crown":"jaw")->lines.front();
            double bottom=-1.;
            for(std::size_t i=0;i<contour.size();++i){
                auto v=contour[i],w=contour[(i+1)%contour.size()];
                if((v.x<p.x)==(w.x<p.x))continue;
                bottom=std::max(bottom,lerp(v.y,w.y,(p.x-v.x)/(w.x-v.x)));
            }
            if(bottom>0&&std::abs(p.y-bottom)<12.) {
                double y=skull({p.x,bottom},continuous?Crown:Jaw).y;
                double target=std::min(q.y,y-1.);
                double cover=1.-range(std::abs(p.y-bottom),2.8,12.);
                q.y=lerp(q.y,target,cover);
            }
        }
        if(p.y>rail.bounds.b-2.)return q;
        const auto& contour=rail.lines.front();
        double lo=500,hi=0;
        for(std::size_t i=0;i<contour.size();++i){
            auto v=contour[i],w=contour[(i+1)%contour.size()];
            if((v.y<p.y)==(w.y<p.y))continue;
            double x=lerp(v.x,w.x,(p.y-v.y)/(w.y-v.y));
            lo=std::min(lo,x);hi=std::max(hi,x);
        }
        if(lo>=hi)return q;
        bool left=p.x<rail.bounds.middle().x;
        double edge=left?lo:hi;
        double d=std::abs(p.x-edge);
        if(d>14.)return q;
        double join=skull({edge,p.y},continuous?Mouth:Lining).x+(left?2.:-2.);
        q.x=lerp(q.x,left?std::max(q.x,join):std::min(q.x,join),1.-range(d,3.5,14.));
        return q;
    }
    Point place(const Stroke& stroke,Point v) const {
        if(u==0)return v+shift;
        Part kind=role(stroke.name);
        if(kind==Grip)kind=RightHand;
        if(a.striding()&&b.striding()&&
           (kind==LeftHand||kind==RightHand||kind==LeftArm||kind==RightArm)){
            bool right=kind==RightArm||kind==RightHand;
            Point root=a.wrist(right),next=b.wrist(right);
            if(kind==LeftHand||kind==RightHand||v.y>=root.y){
                double free=ratio(v.y,root.y,root.y+34.);
                double t=u-.09*u*(1.-u)*free;
                return mix(root,next,t)+(v-root)*lerp(1.,strokeWidth(a,b),t)+shift;
            }
        }
        if(kind==LeftArm||kind==RightArm||kind==LeftLeg||kind==RightLeg){
            Point moved=along(v,kind);
            if((kind==LeftArm||kind==RightArm)&&a.key.id>=5913&&a.key.id<=5932){
                Point goal=v+(moved-v)*(1./u);
                moved=mix(v,covered(v,goal,kind),u);
            }
            return moved+shift;
        }
        if((a.close()||a.key.id==5928)&&(b.close()||b.key.id==5928)
           &&(kind==Ribs||kind==Back)){
            // The upper left arc is the fourth fragment on the approach.
            // Its tip reaches the near shoulder before the bottom rib
            // leaves the frame. Match only the corresponding arc.
            bool left=stroke.bounds.middle().x<a.key.box("nose").middle().x;
            auto first=a.key.id==5928?"rib-3":"rib-0";
            auto next=b.key.id==5928?"rib-3":"rib-0";
            Part side=left?LeftArm:RightArm;
            Point goal=arch(v,a.bounds[side],b.bounds[side]);
            if(stroke.name==first)
                goal=arch(v,stroke.bounds,b.key.box(next));
            else if(a.close()&&b.close()&&stroke.name=="rib-1")
                goal=arch(v,stroke.bounds,b.key.box("rib-1"));
            // During the fast withdrawal the right arch runs into the
            // shoulder on 5928. Only the visible cap is its destination.
            // Both dark undersides must descend with their own arches.
            if(a.close()&&b.key.id==5928&&(kind==Back||stroke.name=="rib-1")){
                auto current=a.key.box(left?"rib-0":"rib-1");
                auto cap=left?b.key.box("rib-3"):Bounds{358.,210.,400.,238.};
                goal=arch(v,current,cap);
            }
            // The dark return stays under the upper arc. In contrast, the
            // low ribs follow the underside of the moving shoulder, whose
            // top can travel much farther than its cropped lower edge.
            if(kind==Back&&a.close()&&b.close()&&stroke.bounds.t<325){
                for(const auto& other:b.key.strokes){
                    if(role(other.name)!=Back||other.bounds.t>=325)continue;
                    if((other.bounds.middle().x<b.key.box("nose").middle().x)==left){
                        goal=arch(v,stroke.bounds,other.bounds);
                        break;
                    }
                }
            }
            return mix(v,covered(v,goal,kind),u)+shift;
        }
        auto aim=[&](Part band){return arch(v,a.bounds[band],b.bounds[band]);};
        Point q=v;
        double t=u;
        switch(kind) {
        case Hip:case Ribs:case Spine:case LeftCollar:case RightCollar:
        case LeftFoot:case RightFoot:case LeftHand:case RightHand:
            q=aim(kind);
            if(kind==LeftFoot||kind==RightFoot||kind==LeftHand||kind==RightHand){
                // Swing the ends with their support. If a foot passes below
                // the aperture carry the last visible part through the edge.
                if(!b.bounds[kind].valid())q.y+=std::max(0.,366-a.bounds[kind].t);
                if(kind==LeftFoot||kind==RightFoot) {
                    auto first=a.bounds[kind],last=b.bounds[kind];
                    if(last.valid()){
                        // A clipped foot has only its top visible. Its printed
                        // height is not a scale for the returning phalanges.
                        double h=std::clamp(last.height()/first.height(),.82,1.22);
                        if(first.b>359.||last.b>359.)
                            q.y=last.t+(v.y-first.t)*h;
                    }
                }
                if(kind==LeftHand||kind==RightHand)
                    t=u-.11*u*(1-u)*ratio(v.y,a.bounds[kind].t,a.bounds[kind].b);
            }
            if(kind==Spine&&(!b.bounds[Spine].valid()||
                 std::abs(b.bounds[Spine].height()-a.bounds[Spine].height())>32))
                q=aim(Ribs);
            break;
        case Back:q=aim(Ribs);break;
        case Aperture:q=arch(v,stroke.bounds,b.key.box(stroke.name));break;
        case Crease:q=crease(stroke,v);break;
        case Brow:q=arch(v,a.eyes,b.eyes);break;
        case Rim:q=skull(v,Crown);break;
        case Rail:q=face(v);break;
        case Temple:case Mouth:case Crown:case Jaw:case Cheek:case Lining:
        case Upper:case Lower:case Facet:q=skull(v,kind);break;
        default:break;
        }
        if(kind==Ribs||kind==Back)q=underShoulder(stroke,v,q);
        return mix(v,covered(v,q,kind),t)+shift;
    }
};
} // namespace laugh
