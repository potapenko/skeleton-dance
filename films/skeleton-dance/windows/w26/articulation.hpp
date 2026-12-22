#pragma once
#include "enamel.hpp"

namespace split {
struct Dancer:Enamel {
    const Motion& time;
    const int event;
    const Color line;
    Dancer(cairo_t* ctx,const Motion& step,bool mono)
        :Enamel(ctx,mono),time(step),event(step.a.key),line(mono?0x121212:dusk){}
    Point joint(int n,int j=0)const{return time.joint(n,j);}
    // On the fastest sweeps the two ink edges must stay on opposite
    // sides of the shaft. Locate the ends at the two joints first,
    // then carry the measured bow in the moving frame of the shaft.
    void longBone(int j){
        const auto& a=time.a.bones[j];
        const auto& b=time.b.bones[j];
        auto start=joint(j),end=joint(j,22);
        auto turn=[&](int side,const Shaft& shaft,int n) {
            Point p=time.transform(side,shaft.axis.front());
            Point q=time.transform(side,shaft.axis.back());
            Point v=q-p,axis=end-start;
            auto rel=time.transform(side,shaft.axis[n])-mix(p,q,n/22.);
            return split::rotate(rel,std::atan2(cross(v,axis),innerProduct(v,axis)));
        };
        Shaft s{};
        for(int i=0;i<23;++i){
            double u=i/22.;
            auto bent=mix(start,end,u)+mix(turn(0,a,i),turn(1,b,i),time.t);
            // A forearm curls back through a short chord at the top of
            // the wave. Preserve its bend with the photographed apex.
            auto observed=joint(j,i);
            bool deep=mag(b.axis.back()-b.axis.front())<42 || mag(a.axis.back()-a.axis.front())<42;
            s.axis[i]=mix(bent,observed,deep?.8:.32);
            double r=time.blend(a.r[i],b.r[i]);
            double flare=std::max(0.,1.-std::min(i,22-i)/3.);
            s.r[i]=std::clamp(r,1.22,4.2)+flare*(j>=4?.9:.53);
        }
        ribbon(s.axis,s.r,j<4?1.43:1.38,1.5,j==5||j==7);
    }
    void cap(Point at,Point axis,double u,double v,double width){
        const double angle=std::atan2(axis.y,axis.x)/kvakva::rad;
        round(at,u,v,angle,width);
    }
    // A stacked pair of flanges. Their angles follow the respective
    // shafts except at the side-on knees pressed under the hands.
    void hinge(int j){
        auto p=joint(j,22);
        auto a=joint(j,19),b=joint(j+1,3);
        auto d=b-a;
        if(j>=4)d={std::clamp(d.x,-4.,4.),std::max(11.,d.y)};
        auto u=d*(1./std::max(1.,mag(d))),v=normal(u);
        const bool largeBend=j>=4&&(event<=63||event>=88);
        double width=j>=4?(largeBend?10.25:7.35):8.26;
        if(j<4 && event>=65 && event<=87)width=6.92;
        if(j<4 && (event==0||event==1||event==19))
            v=split::rotate(v,(j?1.:-1.)*.86);
        if(j<4 && (event==6||event==7))v={1.,j==0?.16:-.12};
        u=normal(v)*(-1.);
        double slant=j==2||j==4?.16:-.15;
        if(event==5 && j==2)return;
        double height=largeBend?5.25:j<4&&(event==6||event==7)?4.1:6.21;
        auto q=[&](double x,double y){return p+v*(x*width)+u*(y*height+slant*x*width);};
        m(q(-.75,-.02));
        this->b(q(-1.32,-.21),q(-.83,-1.2),q(-.36,-.86));
        this->b(q(-.08,-.74),q(.17,-1.24),q(.55,-.93));
        this->b(q(.99,-1.13),q(1.24,-.27),q(.75,-.04));
        this->b(q(1.21,.11),q(.98,.91),q(.49,.9));
        this->b(q(.22,.71),q(-.05,1.23),q(-.38,.88));
        this->b(q(-.96,1.31),q(-1.25,.02),q(-.75,-.02));
        close();
        glaze(q(-.29,-.53),width*1.88,1.33);
        if(!(event==7 && j<4) && !(largeBend && event>=89)){
            m(q(-.79,-.03));
            this->b(q(-.48,.37),q(-.05,-.41),q(.3,-.13));
            this->b(q(.56,.04),q(.71,-.07),q(.81,-.02));
            stroke(1.2,line);
        }
    }
    void leg(int side){
        int j=4+side*2;
        auto hip=joint(j);
        auto socket=time.body(3);
        if(event==4||event==5||event==60||event==61||event==62) {
            auto root=mix(hip,socket,.53);
            band(hip,mix(hip,root,.4),root,root,4.6,6.,8.,6.8);
            glaze(root,28,1.4);
        }
        longBone(j);
        longBone(j+1);
        if(!(event==3&&time.t==0))hinge(j);
        cap(hip,Point{1,side==0?-.19:.15},6.95,4.85,1.36);
    }
    void arm(int side){
        int j=side*2;
        auto at=joint(j);
        auto collar=mix(time.body(1),time.body(0),.34);
        if(mag(at-collar)>9 && !(side==1&&event>=70&&event<=73)
                && !(side==0&&event>=76&&event<=81)){
            auto root=mix(at,collar,.62);
            band(at,mix(at,root,.21)+Point{0,-5},mix(at,root,.64),root,3.,5.3,4.,3.);
            glaze(at+Point{-2,-4},22,1.34);
        }
        longBone(j);
        longBone(j+1);
        hinge(j);
        cap(at,Point{side==0?1.:-1.,-.82},5.69,4.34,1.43);
        if(!contact())cap(joint(j+1,22),normal(joint(j+1,22)-joint(j+1,19)),6.52,3.47,1.22);
    }
    static bool fan(int k,int side) {
        return k==74||k==75||k==76||(side? k==69||k==70:k==80||k==81);
    }
    void palm(Point start,Point end,double thick,double sign,double taper){
        auto d=end-start;
        auto n=normal(d);
        // Two articulated plates divided by an oblique joint. At the
        // knees the plates are nearly horizontal and overlap the legs.
        auto q=[&](double u,double y){return start+d*u+n*y;};
        auto a=q(.45+sign*.13,-thick*.91),z=q(.45-sign*.13,thick*.91);
        m(q(0,-thick*taper));
        this->b(q(.19,-thick*.88),q(.24,-thick),a);
        this->b(q(.4,-thick*.22),q(.45,thick*.6),z);
        this->b(q(.08,thick*.92),q(-.1,thick*.72),q(-.08,0));
        this->b(q(-.08,-thick*.19),q(-.06,-thick*taper),q(0,-thick*taper));
        close();glaze(q(.5,-thick*.7),mag(d)*1.25,1.2);
        m(a);
        this->b(q(.7,-thick*1.18),q(.92,-thick*.98),q(1,-thick*.84));
        this->b(q(1.09,-thick*.47),q(1.09,thick*.64),q(1,thick*.91));
        this->b(q(.84,thick*1.04),q(.58,thick*.98),z);
        this->b(q(.45,thick*.6),q(.4,-thick*.22),a);
        close();glaze(q(.5,-thick*.7),mag(d)*1.25,1.15);
    }
    void hand(int h) {
        const int i=h%2;
        const bool foot=h>=2;
        if(!foot&&event==3&&contact())return;
        int chain=foot?5+2*i:1+2*i;
        auto root=joint(chain,22);
        const auto& a=time.a.hands[h];
        const auto& b=time.b.hands[h];
        auto aa=time.transform(0,a.palm),bb=time.transform(1,b.palm);
        auto ra=time.transform(0,time.a.bones[chain].axis[22]);
        auto rb=time.transform(1,time.b.bones[chain].axis[22]);
        int ka=time.a.key,kb=time.b.key;
        bool fa=foot&&fan(ka,i),fb=foot&&fan(kb,i);
        double fanOut=time.blend(fa,fb);
        // At a planted profile the toe stays on the floor. The two
        // intervening foreshortened feet swivel around the ankle.
        Point pad=foot ? mix(aa,bb,time.t):root+arc(aa-ra,bb-rb,time.t);
        auto radial=arc(a.fingers[1].back()-a.palm,b.fingers[1].back()-b.palm,time.t);
        double spread=time.blend(ka<60?5.43:8.75,kb<60?5.43:8.75);
        const double r=foot?1.36+fanOut*.45:time.blend(ka<60?1.15:1.31,kb<60?1.15:1.31);
        for(int j=0;j<3;++j){
            if(foot && j==1 && fanOut<.09)continue;
            Digit axis{};
            std::array<double,13> widths{};
            auto shadeAxis=[&](const Hand& source,int side,int n){
                auto d=source.fingers[1].back()-source.palm;
                auto p=source.fingers[j][n];
                // Two short oblique tips cross the top edge while the
                // distal plate is still out of view. Rotate with the hand
                // on the two approaches to this drawing.
                if(h==0&&(side?kb:ka)==83){
                    auto tip=source.fingers[j].back();
                    if(tip.y>4)p={159.+30*(1.-n/12.),10.-24*(1.-n/12.)};
                    else if(tip.x<170)p={156.+29*(1.-n/12.),3.8-25*(1.-n/12.)};
                    else p.y=std::min(-3.,p.y);
                }
                auto xy=time.transform(side,p)-time.transform(side,source.palm);
                return split::rotate(xy,std::atan2(cross(d,radial),innerProduct(d,radial)));
            };
            for(int n=0;n<13;++n) {
                double u=n/12.;
                axis[n]=pad+mix(shadeAxis(a,0,n),shadeAxis(b,1,n),time.t);
                widths[n]=r*(1+.19*(1-u)-.7*std::pow(u,6));
            }
            if(foot){
                // A toe rotates in the plane of the lawn. The vertical
                // projection shortens during the swivel.
                for(int n=0;n<13;++n)
                    axis[n].y=std::min(axis[n].y,time.blend(
                        time.transform(0,a.fingers[j][n]).y,
                        time.transform(1,b.fingers[j][n]).y)+1.1);
            }
            ribbon(axis,widths,foot?.96:1.04,1.73);
        }
        if(h==1 && ka>=82 && ka<=86){
            auto tip=time.transform(0,time.a.thumb)+pad-aa;
            auto base=mix(root,pad,.62);
            band(base,mix(base,tip,.4),mix(base,tip,.7),tip,2.,1.9,1.6,.54);
            glaze(pad,32,1.);
        }
        if(foot){
            auto seat=root+Point{0,7-3*fanOut};
            if(ka==75||kb==75){
                double forward=time.blend(ka==75,kb==75);
                seat=seat+Point{i?forward:0.,(i?2.:0.)*forward};
            }
            if(fanOut<.95){
                auto tail=seat+(seat-pad)*.69;
                cap(mix(seat,tail,.56),seat-tail,10.1*(1.-fanOut),3.3,1.25);
            }
            double extent=mag(pad-seat);
            if(extent>1. && !(fanOut>.85 && extent<6.)){
                Point n=normal(pad-seat);
                auto p=[&](double x,double y){return mix(seat,pad,x)+n*y;};
                m(p(.1,-2.9));
                this->b(p(.29,-4.1),p(.75,-4.4),p(.9,-3.75));
                this->b(p(1.17,-2.4),p(1.14,3.12),p(.94,3.93));
                this->b(p(.64,4.25),p(.42,3.73),p(.1,3.31));close();
                glaze(seat+Point{-2,-5},34,1.27);
            }
            cap(seat,Point{1,i==1?fanOut*.13:0.},9.1+fanOut*.17,3.65-1.4*fanOut,1.23);
        } else if(!contact()){
            double sign=i?-1.:1.;
            palm(root,pad,spread,sign,.71);
        }
    }
    bool lumbarTip(const Tracing& tr)const{
        if(tr.role!=3)return false;
        const bool west=event>=77&&event<=79, east=event>=71&&event<=73;
        if(!(west||east))return false;
        return std::all_of(tr.path.begin(),tr.path.end(),[&](Point q){
            return west ? q.x>=164&&q.x<=207&&q.y>=178&&q.y<=189
                        : q.x>=287&&q.x<=331&&q.y>=179&&q.y<=192;
        });
    }
    void chest(){
        // The underside is solid dark ink, distinct from the open
        // spaces under the long arms and between the knees.
        const Point base=time.body(2),hip=time.body(3);
        const bool high=event>=63&&event<=88;
        auto waist=hip-base;
        auto dir=normal(waist);
        if(mag(waist)>1){
            double lean=std::clamp((std::abs(waist.x)-16.)/30.,0.,1.);
            auto start=base+Point{0.,lean*2.};
            auto end=hip-Point{0.,lean*6.5};
            band(start,mix(start,end,.3),mix(start,end,.65),end,5.-lean,4.8-lean*2.,4.8-lean,5.);
            glaze(base+dir*6.,mag(waist)*1.65,1.45);
        }
        if((event>=77&&event<=79)||(event>=71&&event<=73)){
            // Keep the leading, central and trailing tips attached
            // when the pelvis displaces sideways. Read the two rolls
            // separately. One tip goes dark as it enters the shadow.
            bool left=event>=77;
            std::array<Point,3> tips=left ?
                 std::array<Point,3>{{{.2,-20.3},{16.7,-22.6},{31.8,-25.8}}} :
                 std::array<Point,3>{{{-27.9,-24.2},{-12.7,-20.7},{.8,-19.}}};
            for(int j=0;j<3;++j){
                Point tip=hip+tips[j];
                Point foot=tip+Point{left?1.55:-2.55,7.7};
                lineTo(foot,tip,4.45,line);
                lineTo(foot,tip,1.76,flat?0xc8c8c8:shade);
                double r=j==1?2.12:1.63;
                round(tip,r,r*1.15,left?15:-17,1.16);
            }
        }
        // At the two profile extremes a row of small dorsal projections
        // emerges above the lumbar column. The thin stalk can disappear
        // into the stone. Attach each surviving tip to its own segment.
        for(auto& tr:time.a.outlines)if(tr.role==3&&!lumbarTip(tr)){
            Point site{};
            for(auto p:tr.path)site=site+p;
            site=site*(1./tr.path.size());
            double span=0;
            for(auto p:tr.path)span=std::max(span,mag(p-site));
            if(span<3.1){
                auto shaft=time.a.torso[3]-time.a.torso[2];
                double u=innerProduct(site-time.a.torso[2],shaft)/std::max(1.,innerProduct(shaft,shaft));
                auto anchor=mix(base,hip,std::clamp(u,0.,1.));
                auto tip=registered(3,site);
                if(mag(tip-anchor)<18){
                    lineTo(anchor,tip,3.1,line);
                    lineTo(anchor,tip,1.35,flat?0xe2e2e2:shade);
                }
            }
        }
        if(event==4||event==5||event==60||event==61||event==62){
            // The crossing arm covers the central bridge. On release
            // the two exposed horns still belong to the same pelvis.
            auto knot=hip+Point{0,3};
            auto p=[&](double x,double y){return knot+Point{x,y};};
            m(p(-29,-8));b(p(-17,-6),p(12,-7),p(28,-8));
            this->b(p(26,4),p(14,1),p(11,7));l(p(-10,7));
            this->b(p(-14,2),p(-25,5),p(-29,-8));close();
            glaze(knot+Point{-17,-18},64,1.28);
        }
        bodyPaths(3);
        // The private rig supplies the measured dark outer cage.
        bodyPaths(4);
        if(high){
            double turn=std::clamp((hip.x-base.x)*-.39,-25.,25.);
            double side=std::clamp((hip.x-base.x)/49.,-1.,1.);
            oval(base.x-2.5*side,base.y-10.1,22.3,14.7,turn);
            fill(line);
        }
        bodyPaths(2);
        if(event==6){
            // The lowest exposed crescent ends just above the elbow
            // in front of the dark grass. It is visible on both sweeps.
            auto p=[&](double x,double y){return base+Point{x,y};};
            m(p(5,-6));this->b(p(10,-11),p(16,-11),p(22,-10));
            this->b(p(26,-6),p(22,3),p(6,-1));close();fill(line);
            m(p(6,-5));this->b(p(11,-2),p(23,-1),p(20,-9));
            this->b(p(24,-11),p(25,-1),p(20,-.4));
            this->b(p(15,1),p(10,-.4),p(6,-5));close();
            glaze(p(-14,-39),73.,0);
        }
        // The top right arc grazes the shoulder when the jaw closes.
        // Its narrow far rim is a hairline on an otherwise black cavity.
        if(event>=82&&event<=86){
            auto p=[&](double x,double y){return base+Point{x,y};};
            m(p(8,-45));
            this->b(p(12,-49),p(30,-45),p(32,-51));
            this->b(p(32,-55),p(26,-57),p(22,-56));
            this->b(p(27,-59),p(34,-56),p(34,-50));
            this->b(p(33,-45),p(23,-47),p(13,-44));
            this->b(p(10,-43),p(8,-41),p(8,-45));
            close();glaze(p(-14,-39),73.,0);
        }
    }
    Point registered(unsigned role,Point p)const{
        // The jaw and sockets change in a single drawing. Move their
        // entire drawing with the cranium, never dissolve two mouths.
        // Rib cage and pelvis follow their own attachment points.
        const unsigned index=role<=1||role>=5?0:role==4?2:role;
        auto offset=time.body(index)-time.transform(0,time.a.torso[index]);
        auto screen=time.transform(0,p);
        if(role<=1||role>=5)return screen+offset;
        if(role==2||role==4){
            auto anchor=time.transform(0,time.a.torso[1]);
            auto end=time.transform(0,time.a.torso[2]);
            double rate=std::clamp((p.y-time.a.torso[1].y)/std::max(18.,end.y-anchor.y),0.,1.);
            return screen+mix(time.body(1)-anchor,offset,rate);
        }
        auto pivot=time.a.torso[3],spine=time.a.torso[2]-pivot;
        double rate=std::clamp((innerProduct(p-pivot,spine)/std::max(1.,innerProduct(spine,spine))-.22)*1.28,0.,1.);
        Point bend=time.body(2)-time.transform(0,time.a.torso[2]);
        return screen+mix(offset,bend,rate);
    }
    void bodyPaths(unsigned role) {
        for(const auto& tr:time.a.outlines)if(tr.role==role){
            // These three tips already travel with the bending stem.
            if(lumbarTip(tr))continue;
            if(role==1 && event==79 && tr.path.size()<8)continue;
            if(event==62&&role==6&&std::all_of(tr.path.begin(),tr.path.end(),
               [](Point p){return p.x>269.&&p.y>217.;}))continue;
            if(role==6&&event==3){
                // A wedge of pale lawn between the two occluded tips
                // must stay outside the hand.
                bool grass=std::all_of(tr.path.begin(),tr.path.end(),
                      [](Point p){return p.x<222 && p.y>253;});
                if(grass)continue;
            }
            Path q;
            q.reserve(tr.path.size());
            for(auto p:tr.path)q.push_back(registered(role,p));
            path(q);
        }
        if(role==0||role==4||role==5)fill(line);
        if(role==1)glaze(time.body(0)+Point{-18,-6},110.,1.59);
        if(role==2)glaze(time.body(2)+Point{-14,-39},73.,1.36);
        if(role==3)glaze(time.body(3)+Point{-18,-22},64.,1.4);
        if(role==6)glaze(joint(1,22)+Point{-4,-7},65.,1.19);
    }
    bool contact()const{return time.t==0&&(event==3||event==62);}
    void draw(bool limbs=true){
        kvakva::Layer state(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        if(limbs){
            // The shin attached to the left planted foot remains in
            // front at the X, even though its knee is now on the right.
            leg(1);leg(0);hand(2);hand(3);
        }
        chest();
        if(limbs) {
            const int front=event==6?1:0;
            arm(1-front);
            if(!contact())hand(1-front);
            arm(front);
            if(!contact())hand(front);
            if(contact()){
                bodyPaths(5);
                if(event==62){hand(1);hand(0);}
                bodyPaths(6);
                if(event==3) {
                    auto origin=joint(1,22);
                    for(int k=0;k<2;++k){
                        auto start=origin+Point{6.2+5.1*k,11.4};
                        auto tip=origin+Point{-5.2+6.2*k,19.9+1.1*k};
                        band(start,mix(start,tip,.4),mix(start,tip,.75),tip,1.59,1.45,1.19,.63);
                        glaze(start,19.,1.02);
                    }
                }
                for(int armIndex:{1,3}){
                    auto a=joint(armIndex,event==62?15:20),b=joint(armIndex,22);
                    auto mid=joint(armIndex,event==62?18:21);
                    band(a,mix(a,mid,.8),mix(mid,b,.35),b,1.74,2.,2.15,1.7);
                    glaze(joint(1,22)+Point{-4,-7},65.,0);
                }
            }
        }
        bodyPaths(0);bodyPaths(1);
        if(event==79){
            // A worn cheek line survives in fragments. The same bend
            // is uninterrupted in the two preceding profile drawings.
            Point h=time.body(0);
            m(h+Point{8.,9.});
            this->b(h+Point{23.,13.},h+Point{17.,16.},h+Point{10.,20.4});
            stroke(1.32,line);
        }
    }
};
} // namespace split
