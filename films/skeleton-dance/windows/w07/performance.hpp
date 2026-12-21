#pragma once
#include "score.hpp"

namespace dare {
inline double norm2(Point p){ return p.x*p.x+p.y*p.y; }
inline double norm(Point p){ return std::sqrt(norm2(p)); }

// Tangents are local to each arc. Pull the handles back at a point of fur,
// the corner of a lid or a valley between claws. Never fillet across it.
struct Pen : Brush {
    using Brush::Brush;
    void loop(const Path& p,double softness=1.) {
        const int n=int(p.size());
        if(n<3)return;
        auto handle=[&](int i,double length){
            Point v=p[i]-p[(i+n-1)%n], w=p[(i+1)%n]-p[i];
            const double a=std::max(.001,norm(v)), b=std::max(.001,norm(w));
            auto tangent=v*(1./a)+w*(1./b);
            const double smooth=range(norm2(tangent),.45,3.42);
            return tangent*(smooth*softness*std::min({length,1.65*a,1.65*b})/6.);
        };
        m(p[0]);
        for(int i=0;i<n;++i){
            int j=(i+1)%n;
            double l=norm(p[j]-p[i]);
            b(p[i]+handle(i,l),p[j]-handle(j,l),p[j]);
        }
        close();
    }
    template<class Points> void strokeThrough(const Points& path,double width, Color colour){
        m(path.front());
        for(std::size_t j=1;j<path.size();++j){
            auto a=path[j-1], z=path[j];
            auto v=j>1?(z-path[j-2])*(1./6.):(z-a)*(1./3.);
            auto w=j+1<path.size()?(path[j+1]-a)*(1./6.):(z-a)*(1./3.);
            b(a+v,z-w,z);
        }
        stroke(width,colour);
    }
};

// The heel, wrists, eyes and tail run on different paths. Bend each
// silhouette about those attachments. A topological change (a hand
// emerging, a tooth disappearing) is made on its actual drawing.
class Gesture {
    struct Joint {
        Point at, delta;
        double radius;
    };
    std::vector<Joint> joints;
    Point gaze, gazeChange;
    double phase;
    bool right;
    int drawing;
    Point socket{}, pull{};
    bool hasSocket=false;
public:
    Gesture(const Cat& a,const Cat& z,const Cue& cue,bool far)
        :gaze(a.joints.at("gaze")),gazeChange(z.joints.at("gaze")-gaze),
         phase(&a==&z?0.:cue.phase()),right(far),drawing(cue.drawing) {
        if(phase==0.)return;
        auto socketHere=a.joints.find("socket");
        auto socketNext=z.joints.find("socket");
        if(socketHere!=a.joints.end()){
            socket=socketHere->second;
            hasSocket=true;
            pull=socketNext==z.joints.end()?gazeChange:socketNext->second-socket;
        }
        for(const auto& [name,p]:a.joints){
            auto found=z.joints.find(name);
            if(found==z.joints.end())continue;
            bool tail=name.find("tail")==0;
            Point delta=found->second-p;
            // At a reversal the free end does not lead its root.
            double t=phase;
            if(tail)t-=.34*t*(1-t)*(name.back()-'0')/6.;
            if(name=="heel"||name=="toe")delta={0,0};
            // On the pass over the face the elbow and palm swing as one.
            if(name=="grip"&&drawing==1734)continue;
            joints.push_back({p,delta*t,tail?72.:name=="spine"?155.:65.});
        }
    }
    Point movePoint(Point p) const {
        if(phase==0)return p;
        // Move control points with their parent in small steps. Re-evaluate
        // weights in the moving pose, especially as the two wrists pass.
        Point q=p;
        constexpr int steps=9;
        for(int k=0;k<steps;++k){
            Point velocity{};
            double weight=0.;
            for(const auto& j:joints){
                const double d=norm2(j.at+j.delta*(double(k)/steps)-q)+j.radius;
                const double w=1./(d*d);
                velocity=velocity+j.delta*w;
                weight+=w;
            }
            q=q+velocity*(1./(steps*weight));
        }
        Point drift=q-p;
        const double face=1.-range(norm(p-gaze),9.,20.);
        drift=mix(drift,gazeChange*phase,face);
        if(hasSocket){
            const double attachment=1.-range(norm(p-socket),4.,right?11.:9.);
            drift=mix(drift,pull*phase,attachment);
        }
        if(right&&drawing==1734&&p.x<312.&&p.y>167.&&p.y<200.){
            // The paw clears the jaw from behind. Rotate the weight-bearing
            // segment off its support rather than stretching its facing edge.
            if(p.x>286&&p.x<310){
                const double v=range(p.y,171.,186.);
                drift=mix(drift,Point{-42.*phase,-14.*phase+3.*phase*(1.-phase)},v);
            }
        }
        bool planted=right ? p.x<397&&(p.x>347||drawing<1773)
                           : p.x>79&&(p.x<123||drawing<1787);
        if(right&&drawing>=1733&&drawing<=1735&&p.x<311)planted=false;
        if(planted)drift=drift*(1.-range(p.y,179,200));
        return p+drift;
    }
    Path bend(const Path& src) const {
        Path v=src;
        if(phase>0.)for(auto& p:v)p=movePoint(p);
        return v;
    }
    // The light shapes stay inside their own moving head. The dark wedge
    // is part of the aperture boundary, not a separate floating pupil.
    Path onFace(const Path& src) const {
        Path v=src;
        for(Point& p:v)p=p+gazeChange*phase;
        return v;
    }
};

struct Performance : Pen {
    const cats::Style& style;
    const Pose &here,&next;
    const Cue& cue;
    Performance(cairo_t* context,const cats::Style& s,const Score& data,const Cue& time)
        :Pen(context),style(s),here(data[time.drawing]),next(data[time.drawing+1]),cue(time){}

    // The right fist hides the stretched nose. It is still attached to
    // the left muzzle and crosses the moon in one unbroken stroke.
    Path stretch() const {
        auto rail=here.nose;
        double u=cue.phase();
        if(cue.drawing==1738)rail.assign(next.nose.size(),Section{{184.5,157.},2.4});
        if(rail.empty())return {};
        if(rail.size()==next.nose.size()){
            for(std::size_t j=0;j<rail.size();++j){
                auto& v=rail[j];const auto& end=next.nose[j];
                v.centre=mix(v.centre,end.centre,u);
                v.halfWidth=lerp(v.halfWidth,end.halfWidth,u);
            }
        }
        if(cue.drawing==1842){
            // The last bend lies across the lifted paw, then withdraws
            // behind it. Match the visible end on the following exposure.
            for(std::size_t i=0;i<rail.size();++i){
                double v=double(i)/(rail.size()-1);
                rail[i].centre=rail[i].centre+Point{lerp(-18.,-43.,v),lerp(5.,11.,v)}*u;
            }
        }
        Path top,low;
        for(auto v:rail){
            top.push_back(v.centre-Point{0.,v.halfWidth});
            low.push_back(v.centre+Point{0.,v.halfWidth});
        }
        // Extend just inside the shoulder of each contour. While free
        // the end is rounded and no longer follows the rising hand.
        top.front().x-=3.;low.front().x-=3.;
        if(cue.drawing==1738){
            top.front().x-=2.;low.front().x-=2.;
            top.back().x+=3.;low.back().x+=3.;
        }
        if(cue.drawing<1839){top.back().x+=2.;low.back().x+=2.;}
        else top.push_back(rail.back().centre+Point{.86,0.});
        top.insert(top.end(),low.rbegin(),low.rend());
        return top;
    }

    void feline(bool right) {
        const auto& cat=here.cast[right];
        Gesture gesture(cat,next.cast[right],cue,right);
        const auto coat=gesture.bend(cat.coat);
        double left=488,rightEdge=0,crest=360;
        for(auto p:coat){
            left=std::min(left,p.x);rightEdge=std::max(rightEdge,p.x);
            crest=std::min(crest,p.y);
        }
        const auto link=right?Path{}:stretch();
        Layer keep(c);
        if(!link.empty()){
            for(auto p:link){rightEdge=std::max(rightEdge,p.x);crest=std::min(crest,p.y);}
        }
        cairo_rectangle(c,left-3,crest-3,rightEdge-left+6,253-crest);
        clip();
        auto shape=[&](){
            Layer cover(c);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
            loop(coat);
            for(auto& v:cat.gaps)loop(gesture.bend(v));
            fill(white);
            if(!link.empty()){loop(link);fill(white);}
            if(right&&cue.drawing==1734&&cue.step>0){
                // Show the elbow taking the hand round the chin, behind the
                // head. The near edge stays at least a forearm wide.
                const double u=cue.phase();
                Point hand{298.-42.*u,189.-14.*u};
                Point elbow{299.-21.*u,166.-10.*u};
                band(hand,hand+Point{0.,-8.},elbow,{293.,156.},5.4,6.3,6.2,5.);
                fill(white);
            }
            if(cue.drawing==1737||cue.drawing==1738){
                if(right){
                    const double t=cue.drawing==1738?cue.phase():0.;
                    oval(191.5+19.*t,157.1-2.*t,10.2,9.8,-19.);
                    fill(white);
                }else{
                    const double t=cue.drawing==1738?cue.phase():0.;
                    oval(181.+2.*t,158.2,6.8,5.,-12.);
                    oval(180.+2.*t,165.2,6.6,7.2,-12.);
                    fill(white);
                }
            }
        };
        auto eyes=cat.eyes;
        // On the impact the near and far whites sweep up together.
        // Keep the folds registered to the whites through the hold.
        auto lids=[&](const Path& src){
            auto v=gesture.onFace(src);
            if(!right&&cue.drawing>=1846){
                for(auto& p:v)p=p+Point{.62,-.36};
            }
            return v;
        };
        for(auto& v:eyes)v=lids(v);
        // Match the direction and two transmission lengths of the pilot.
        // The clipped group is continuous over the wrist, jaw and heel.
        if(style.flat){
            cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
            shape();
            auto mask=cairo_pop_group(c);
            color(0x101010);cairo_mask(c,mask);
            cairo_pattern_destroy(mask);
        }else{
            // The tail lifts before the body. Lighting the back from the
            // top of the moving silhouette would dim the held head.
            auto back=[&](const Cat& pose){
                auto joint=pose.joints.find("spine");
                return joint==pose.joints.end()?118.:joint->second.y-12.;
            };
            double h=lerp(back(cat),back(next.cast[right]),cue.phase());
            if(right&&cue.drawing>=1734)h=std::min(h,110.);
            const double centre=right?362.:123.;
            Gradient fur(centre,h,centre+(right?-12.:12.),213);
            fur.at(0,right?0x2a2241:0x292044);
            fur.at(.33,right?0x18132e:0x15122f);
            fur.at(.74,0x0a0920);fur.at(1,0x0d0c24);
            silhouette(shape,fur,{style.fromRight()?-.67:.67,.84},
                       right?0xf5bfb1:0xcab6ee,.87);
        }
        if(cue.drawing<1608){
            // Two whiskers on each side. An inward rim on both edges of
            // a hair nearly as fine as the ink line would erase the hair.
            auto strokeHair=[&](Point root,Point control,Point tip,double width){
                m(gesture.movePoint(root));
                b(gesture.movePoint(control),gesture.movePoint(control),gesture.movePoint(tip));
                stroke(width,cats::pen);
            };
            if(right){
                strokeHair({296.,195.7},{292.,195.1},{289.6,195.8},1.05);
                strokeHair({295.,197.7},{289.,199.4},{286.5,201.8},1.19);
            }else{
                strokeHair({176.,194.6},{182.1,194.4},{186.4,193.3},1.16);
                strokeHair({175.,196.5},{178.,197.6},{180.,198.8},.98);
            }
        }
        for(const auto& eye:eyes){
            Point at{};
            for(auto p:eye)at=at+p;
            at=at*(1./eye.size());
            if(!style.flat)halo(at,11,12,0xffb966,.13);
            loop(eye);
            if(style.flat)fill(0xf5f5f5);
            else{
                Gradient iris(at.x-4,at.y-6,at.x+3,at.y+7);
                iris.at(0,0xfffdf1);iris.at(.68,0xfff3b6);iris.at(1,0xffbf61);
                fill(iris);
            }
        }
        for(auto& f:cat.lids){loop(lids(f));fill(cats::pen);}
        for(auto& v:cat.teeth){loop(gesture.onFace(v));fill(style.flat?0xececec:0xffefca);}
    }
};
} // namespace dare
