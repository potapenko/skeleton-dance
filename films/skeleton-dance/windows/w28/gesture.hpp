#pragma once
#include "book.hpp"

namespace playphraseme::w28 {

inline double dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
inline double norm2(Point p){return dot(p,p);}

// Interpolate a single articulated drawing. When the order of the arms
// changes, the nearer exposure supplies the occlusion. There is no mix of
// two pictures. Rigid local rotations preserve the thickness of the sticks.
class Gesture {
    const Pose &from,&to;
    double part;

    static double proximity(Point p,Point a,Point b){
        Point axis=b-a;
        return norm2(p-mix(a,b,unit(dot(p-a,axis)/std::max(.1,norm2(axis)))));
    }

    static Point turn(Point p,double a){
        double c=std::cos(a),s=std::sin(a);
        return {p.x*c-p.y*s,p.x*s+p.y*c};
    }

    Point follow(Point p,const Rig& first,const Rig& last)const{
        double sum=0;
        Point start{},end{};
        std::array<double,16> weights{};
        for(size_t i=0;i<first.size();++i){
            auto a=first[i],b=last[i];
            if(a.radius==0||b.radius==0)continue;
            double d=norm2(p-a.p)+a.radius*a.radius*1.55;
            weights[i]=a.radius/(d*d);
            sum+=weights[i];
            start=start+a.p*weights[i];
            end=end+b.p*weights[i];
        }
        if(sum<=0)return p;
        start=start*(1/sum);
        end=end*(1/sum);
        double real=0,imaginary=0;
        for(size_t i=0;i<first.size();++i){
            Point a=first[i].p-start,b=last[i].p-end;
            real+=dot(a,b)*weights[i];
            imaginary+=(a.x*b.y-a.y*b.x)*weights[i];
        }
        double spin=std::clamp(std::atan2(imaginary,real),-.75,.75);
        return mix(start,end,part)+turn(p-start,part*spin*.61);
    }

    // Integrate the two grips in one continuous velocity field. At an
    // occlusion they may occupy the same point. Keep their order on the
    // source drawing and carry the bend through the crossing only once.
    Point swing(Point p,Point ordinary)const{
        Point v{};
        double total=0;
        const auto& a=from.lead;
        const auto& b=to.lead;
        for(int i:{7,11}){
            Point wrist=a[i+2].p,end=a[i+3].p,next=b[i+2].p;
            Point elbow=a[i+1].p,shaft=wrist-elbow;
            double reach=unit(dot(p-elbow,shaft)/std::max(1.,norm2(shaft)));
            double d=std::min(proximity(p,elbow,wrist),proximity(p,wrist,end));
            double weight=1./(900.+d);
            weight*=weight;
            Point off=p-wrist;
            Point hinge=b[i+1].p-elbow;
            Point shift=mix(hinge,next-wrist,reach);
            // The foreshortened knob traces a shorter sweep. Restrict
            // the angular correction to the visible end of the stick.
            Point u=end-wrist,q=b[i+3].p-next;
            double angle=std::atan2(u.x*q.y-u.y*q.x,dot(u,q));
            double tip=unit(dot(off,u)/std::max(1.,norm2(u)));
            double roll=std::clamp(angle,-.87,.87)*part;
            double fade=(1.-range(proximity(p,wrist,end),50.,920.))*tip;
            // In a strongly foreshortened backswing the rod lies against
            // the sleeve. Leave the moving crook on the forearm channel.
            if(dot(shaft,u)<0)fade*=range(reach,.70,.98);
            Point swingEnd=turn(off,roll)-off;
            v=v+(shift*part+swingEnd*fade)*weight;
            total+=weight;
        }
        return mix(ordinary,p+v*(1./total),range(p.x,200.,287.));
    }

public:
    static bool incoming(const Pose& base,double phase){
        // From the crouch the ribs begin to rise before the low fingers
        // turn out. Keep the folded grip until the opening on 7072.
        if(base.key==7068)return false;
        // Move the more complete contour through the bottom edge on
        // entry. The clipped edge of a previous pose must not float up.
        return phase>.5 || (base.key>=7117&&base.key<7120&&phase>0.);
    }
    Gesture(const Pose& one,const Pose& two,double phase)
        :from(incoming(one,phase)?two:one),to(incoming(one,phase)?one:two),
         part(one.key==two.key?0.:(incoming(one,phase)?1.-phase:phase)){}
    const Pose& pose()const{return from;}

    // Match the turn and the aperture independently. The old eye does
    // not cross the switch to the narrowed, inked expression.
    Rig gaze()const{
        auto result=from.gaze;
        if(result.empty()||!part)return result;
        if(to.gaze.empty()){
            for(int i:{0,2})result[i].p=move(result[i].p,face);
        }else{
            for(size_t i=0;i<result.size();++i){
                result[i].p=mix(result[i].p,to.gaze[i].p,part);
                result[i].radius=lerp(result[i].radius,to.gaze[i].radius,part);
            }
        }
        return result;
    }

    Point move(Point p,Material material)const{
        if(!part||material==hedge)return p;
        if(material==partner||material==hollows){
            Point result=follow(p,from.second,to.second);
            // Hold the floor contact through the flexion of the back.
            if(std::max(from.key,to.key)<7038)
                result=mix(result,p,range(p.y,244.,306.));
            if(from.key==7068&&to.key==7072)
                result=mix(result,p,range(p.x,321.,352.)*range(p.y,310.,336.));
            return result;
        }
        if(material==player||material==sockets){
            if(from.key>=7093&&to.key>=7093)return p;
            auto moved=follow(p,from.lead,to.lead);
            // Both wrists are loaded. The separate ink on a palm can
            // belong to the gripped ribs in projection. Advance hand,
            // wrist and the bone inside the grip together until clear.
            if(from.key==7068&&to.key==7072){
                const double d=std::min(norm2(p-from.lead[9].p),norm2(p-from.lead[13].p));
                const double contact=1.-range(d,24.*24.,52.*52.);
                if(contact>0.)moved=mix(moved,move(p,partner),contact);
            }
            if(p.y>288&&p.x<226&&std::max(from.key,to.key)<7051)
                return mix(moved,p,range(p.y,288,298));
            // The right heel holds its place as the left foot slides.
            // Do not carry it up with the departing hand on the hip.
            if(std::min(from.key,to.key)>=7051&&p.x>145.&&p.x<226.){
                // First the toe tips, then the whole sole. The ankle
                // can still rock over them until the sticks are clear.
                double weight=std::min(from.key,to.key)>=7054 ? 1. : range(p.x,166.,193.);
                moved=mix(moved,p,weight*range(p.y,277.,296.));
            }
            if(std::max(from.key,to.key)<=7040&&p.x>200.)return swing(p,moved);
            return moved;
        }

        // Comb, bill and enclosed eye travel with the same face. Pins at
        // the ankle let the two shins straighten while the grip stays put.
        const auto& a=from.lead;
        const auto& b=to.lead;
        auto head=p+(b[0].p-a[0].p)*part;
        if(material==comb||material==face)return head;
        auto moved=follow(p,a,b);
        if(material==body)
            moved=mix(head,moved,range(norm2(p-a[0].p),2100,9800));
        if(from.key>=7145&&to.key>=7145&&p.x>135&&p.x<289)
            moved=mix(moved,p,range(p.y,281,340));
        return moved;
    }
};

// Cubics share endpoint tangents on smooth portions. Reduce the handles
// at an abrupt turn to retain the corner of a tooth, a comb tip or a notch.
inline void drawPaths(cairo_t* c,const Gesture& action,Material kind){
    std::vector<Point> pts,handles;
    cairo_new_path(c);
    cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
    for(const auto &path:action.pose().paths[kind]){
        size_t n=path.size();
        if(n<3)continue;
        pts.resize(n);handles.resize(n);
        for(size_t i=0;i<n;++i)pts[i]=action.move(path[i],kind);
        for(size_t i=0;i<n;++i){
            Point l=pts[i]-pts[(i+n-1)%n],r=pts[(i+1)%n]-pts[i];
            double a=std::sqrt(norm2(l)),b=std::sqrt(norm2(r));
            double cosine=dot(l,r)/std::max(.0001,a*b);
            double tension=range(cosine,-.16,.83);
            handles[i]=(l*(1./std::max(.05,a))+r*(1./std::max(.05,b)))*(.175*tension);
        }
        cairo_move_to(c,pts[0].x,pts[0].y);
        for(size_t i=0;i<n;++i){
            size_t j=(i+1)%n;
            double d=std::sqrt(norm2(pts[j]-pts[i]));
            Point a=pts[i]+handles[i]*d,b=pts[j]-handles[j]*d;
            cairo_curve_to(c,a.x,a.y,b.x,b.y,pts[j].x,pts[j].y);
        }
        cairo_close_path(c);
    }
}
} // namespace playphraseme::w28
