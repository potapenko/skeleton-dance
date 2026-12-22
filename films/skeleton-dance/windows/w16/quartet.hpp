#pragma once
#include "score.hpp"

namespace quartet {
inline Point direction(Point v) {
    return v*(1./std::max(.001,std::hypot(v.x,v.y)));
}

struct Dancer: Brush,Pose {
    using Pose::scale;
    const bool mono;
    const Color ink,ivory;
    const double pen;
    Dancer(cairo_t* ctx,const Book& book,const Cue& cue,int who,bool flat)
        :Brush(ctx),Pose(book,cue,who),mono(flat),ink(flat?0x101010:0x0a0820),
         ivory(flat?0xdcdcdc:0xfff0ce),pen(std::max(.86,1.38*scale)) {}

    // Cubic arc through the observed knots. Reduce the tangents at the
    // cheek break or a corner instead of rounding it into an ellipse.
    template<class At> void loop(int n,At get,double tension=.157) {
        m(get(0));
        for(int j=0;j<n;++j) {
            Point prev=get((j+n-1)%n),p=get(j),q=get((j+1)%n),next=get((j+2)%n);
            auto tangent=[&](Point delta) {
                double dist=std::hypot(q.x-p.x,q.y-p.y);
                return delta*std::min(tension,.51*dist/std::max(.01,std::hypot(delta.x,delta.y)));
            };
            b(p+tangent(q-prev),q-tangent(next-p),q);
        }
        close();
    }

    void enamel(Point centre,double radius,double weight=1) {
        if(mono){fillEdge(ivory,pen*weight,ink);return;}
        // The teeth and mandible are part of the cranium path. Neither
        // takes a new light when the head turns on the spine.
        Point source=centre+Point{-.27,-.39}*radius;
        Gradient g(source.x,source.y,1.82*radius);
        g.at(0,0xfff8dc);g.at(.26,ivory);g.at(.63,0xe7d2ac);
        g.at(.87,0xddc99f);g.at(1,0xcdbda7);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(g.p,CAIRO_DITHER_BEST);
#endif
        fillEdge(g,pen*weight,ink);
    }

    double profileAmount() const {
        auto profile=[](int k) {
            if(k==3848||k==3888)return .45;
            if(k==3849||k==3887)return .73;
            if((k>=3850&&k<=3868)||k==3886)return 1.;
            return 0.;
        };
        return lerp(profile(from.get(0)),profile(to.get(0)),t);
    }

    void face() {
        auto centre=joint(Dome);
        const double s=std::max(.57,scale);
        if(key==3653){
            // Only the narrow rim clears the marker. There is no exposed eye.
            bool right=lane>=2;
            double x=right?265.:205.;
            double dx=right?1.:-1.;
            move(x,144.3);curve(x+2.9*dx,145.5,x+3.2*dx,151.7,x,155.2);
            close();enamel({x,149},6);return;
        }
        // In the travelling profile the back of the jaw is a flange,
        // not the first tooth. Preserve the short upright interior line.
        const double hinge=profileAmount()*s;
        auto profile=[&](int i){
            Point p=skull(i);
            if(i==17)p=p+Point{-1.9,1.0}*hinge;
            if(i==18)p=p+Point{-4.25,.6}*hinge;
            if(i==19)p=p+Point{-4.6,.65}*hinge;
            if(i==20)p=p+Point{-3.1,.54}*hinge;
            return p;
        };
        loop(21,profile,.148);
        enamel(centre+Point{0,1}*s,19.6*s,1.12);
        Layer keep(c);
        loop(21,profile,.148);
        clip();
        for(int j:{21,29,37}) {
            loop(8,[&](int i){return skull(j+i);},j==37?.1:.155);
            fill(ink);
        }
        if(hinge>.02){
            Point upper=skull(20)+Point{1.35,.17}*s;
            Point lower=skull(18)-Point{.78,1.06}*s;
            Point sta=mix(upper,lower,.40);
            Point start=mix(sta,upper,hinge/s),stop=mix(sta,lower,hinge/s);
            m(start);
            b(mix(start,stop,.33)+Point{.31,0},mix(start,stop,.75),stop);
            stroke(1.29*hinge,ink);
        }
        Point u=skull(45),v=skull(46);
        u=mix(u,v,.08*hinge);
        Point mid=mix(u,v,.5),ex=direction(v-u),ey=normal(ex);
        // Ink against the closed bite, with short separate cuts into
        // both rows. A turn or an obstruction can conceal a division.
        m(u);b(mix(u,v,.29)+ey*(.32*s),mix(u,v,.69)+ey*(.22*s),v);
        stroke(std::max(.72,1.36*s),ink);
        int teeth=event.get(162);
        for(int j=0;j<teeth;j++){
            double offset=from.get(162)==to.get(162)?value(163+j):event.v[163+j];
            Point tooth=mid+ex*(offset*s);
            double h=std::max(1.,s*(2.57-.032*std::abs(offset)));
            band(tooth-ey*h,tooth-ey*(.56*h),tooth+ey*(.48*h),tooth+ey*(1.27*h),
                 .45*s,1.31*s,1.19*s,.49*s,8);
            fill(ink);
        }
    }

    void collar() {
        if(key<3667)return;
        auto a=joint(Shoulder),z=joint(ShoulderR);
        Point collar=mix(cage(2),cage(3),.13);
        Point chin=skull(16);
        if(chin.y<collar.y){
            Point start=mix(skull(16),skull(15),.11)-Point{0,2.8*scale};
            Point root=mix(collar,start,.22);
            Point dx=normal(collar-start)*(4.2*scale);
            band(start,mix(start,root,.38),root,collar+Point{0,2}*scale,
                 4.8*scale,4.1*scale,4.3*scale,5.2*scale);
            enamel(root,6*scale);
            if(std::hypot(chin.x-collar.x,chin.y-collar.y)>6.8*scale){
                Point ring=mix(start,collar,.55);
                band(ring-dx*1.4,ring-dx*.65,ring+dx*.73,ring+dx*1.42,
                     .63*scale,1.46*scale,1.31*scale,.6*scale);
                enamel(ring,6*scale,.61);
            }
        }
        for(auto tip:{a,z})if(tip.y){
            auto d=tip-collar;
            Point bend{0,1.3*scale};
            tip=tip-direction(d)*(1.7*scale);
            band(collar,collar+d*.31+bend,collar+d*.75,tip,
                 2.5*scale,1.8*scale,1.65*scale,2.15*scale);
            enamel(mix(collar,tip,.5),10*scale);
        }
    }

    void backbone() {
        if(key<3669)return;
        Point top=joint(Arch),base=basin(9);
        double length=std::hypot(base.x-top.x,base.y-top.y);
        if(length<.1)return;
        Point n=normal(base-top);
        double w=scale*(key<3722?1.65:3.4);
        Point a=top-direction(base-top)*(2*scale),z=base+direction(base-top)*(2*scale);
        band(a,mix(a,z,.3),mix(a,z,.62),z,w,w*.9,w*.84,w);
        enamel(mix(a,z,.5),1.4*w);
        if(key<3722)return;
        int ridges=std::clamp(int(std::round(length/(4.85*scale))),1,4);
        for(int j=0;j<ridges;j++){
            Point p=mix(a,z,(.58+j)/ridges);
            auto dx=n*((j%2==0?6.85:5.96)*scale);
            Point dy=direction(z-a)*std::min(2.6*scale,.51*length/ridges);
            m(p-dx);
            b(p-dx*.9-dy*1.3,p+dx*.83-dy,p+dx);
            b(p+dx*.82+dy*1.24,p-dx*.72+dy,p-dx);
            enamel(p,6*scale,.65);
        }
    }

    void chest() {
        if(key<3667)return;
        loop(21,[&](int i){return cage(i);});
        enamel(mix(cage(2),joint(Arch),.45),24*scale);
        // Each intercostal shadow has its own top and bottom edge. The
        // sternum turns across the cage on the two outward profiles.
        for(int j=0;j<8;j++){
            loop(8,[&](int i){return cage(21+j*8+i);});
            fill(ink);
        }
        loop(12,[&](int i){return cage(85+i);});
        fill(ink);
        if(key>=3750&&std::abs(value(4))<.48) {
            for(int side:{-1,1}){
                Point p=mix(cage(89),cage(95),.58)+Point{side*7.5,.55}*scale;
                Point x{3.4*scale,side*1.5*scale};
                band(p-x,p-x*.35,p+x*.35,p+x,.2*scale,1.32*scale,1.8*scale,.23*scale,9);
                fill(mono?0x999999:0xddc99f);
            }
        }
    }

    void pelvis() {
        if(key<3669)return;
        loop(22,[&](int i){return basin(i);});
        enamel(mix(basin(9),basin(20),.5),23*scale);
    }

    void shaft(int index,Point start,Point end) {
        if(!start.y||!end.y)return;
        Point d=end-start;
        if(std::hypot(d.x,d.y)<.25)return;
        Point n=normal(d);
        int field=44+index*3;
        double w=value(field+1),r=value(field+2);
        double flex=value(field)*1.33;
        Point p=start+d*.29+n*flex,q=end-d*.29+n*flex;
        // Two tapering shafts with a flare at the shared articulation.
        band(start,p,q,end,w*1.39,w*.77,r*.76,r*1.39,16);
        if(mono){fillEdge(ivory,pen,ink);return;}
        Point centre=mix(start,end,.5)+n*(flex*.75);
        Point dx=n*((r+w)*.7);
        if(dx.x+dx.y<0)dx=dx*(-1);
        Gradient g(centre.x-dx.x,centre.y-dx.y,centre.x+dx.x,centre.y+dx.y);
        g.at(0,0xfff6d5);g.at(.43,ivory);g.at(.81,0xe6d0a5);g.at(1,0xd7c2a4);
        fillEdge(g,pen,ink);
    }

    void jointEnd(Point p,Point axis,double r) {
        if(!p.y)return;
        Layer keep(c);
        shift(p.x,p.y);
        rotate(std::atan2(axis.y,axis.x)/rad);
        scaleJoint(r);
    }
    void scaleJoint(double r) {
        Brush::scale(r,r);
        move(-1.22,-.2);curve(-1.3,-.87,-.57,-1.1,-.05,-.79);
        curve(.74,-1.4,1.4,-.67,1.11,.01);
        curve(1.3,.83,.62,1.09,.06,.83);
        curve(-.59,1.18,-1.4,.78,-1.22,-.2);
        enamel({0,0},1.32,1/r);
    }
    void foot(int side) {
        auto ankle=joint(Ankle+side*4),toe=joint(Toe+side*4);
        if(!ankle.y||!toe.y)return;
        const int off=406+side*2;
        Point ex=direction(toe-ankle),ey=normal(ex);
        Point sag=ey*(value(off)*1.32);
        const bool outside=key==3751&&((lane==0&&!side)||(lane==3&&side));
        Point heel=ankle+Point{0,(outside?4.1:2.)*scale};
        Point a=heel-ex*((outside?12.25:8.55)*scale);
        Point z=toe;
        Point b1=mix(ankle,z,.22)+sag,b2=mix(ankle,z,.65)+sag;
        if(outside){
            a.y=heel.y;
            b1={b1.x,heel.y};
            b2={b2.x,heel.y-.66};
        }
        // At the crossover, the free foot skims the shin in front.
        // The lower heel rolls the other way and exposes the joints.
        const double crossing=lerp(from.get(0)==3860?1.:0.,to.get(0)==3860?1.:0.,t);
        if(crossing>0) {
            if(side){
                heel.y+=3.55*crossing;
                a=mix(a,ankle+Point{-10.2,6.15},crossing);
                z=mix(z,ankle+Point{41.35,2.86},crossing);
                b1=mix(b1,ankle+Point{7.4,5.03},crossing);
                b2=mix(b2,ankle+Point{33.15,2.45},crossing);
            } else {
                heel.y+=1.54*crossing;
                a=mix(a,ankle+Point{14.1,3.6},crossing);
                z=mix(z,ankle+Point{-38.8,-1.25},crossing);
                b1=mix(b1,ankle+Point{-6.2,3.9},crossing);
                b2=mix(b2,ankle+Point{-29.8,5.15},crossing);
            }
        }
        double width=lerp(outside?4.05:3.35,side?4.58:4.66,crossing)*scale;
        if(key<=3657)a=ankle-ex*scale;
        // The toe tapers and bends up off the ground as the heel rises.
        auto solePath=[&](){
            Point join=outside?heel:mix(ankle,heel,crossing);
            m(z);
            b(z-ex*(.78*scale)-ey*width,b2-ey*width,b1-ey*(.8*width));
            b(join-ey*(width*1.18),a-ey*(1.2*width),a);
            b(a+ey*(width*.94),heel+ey*(width*1.39),b1+ey*(.86*width));
            b(b2+ey*width,z-ex*(.87*scale)+ey*width,z);
        };
        solePath();
        enamel(mix(ankle,z,.46),std::max(8.,.72*std::hypot(z.x-a.x,z.y-a.y)),.9);
        if(key>3657) {
            Point k=direction(joint(Knee+side*4)-ankle);
            Point dx=normal(k)*scale;
            auto p=ankle+k*(2.7*scale);
            m(p-dx*1.6);
            b(p-dx*4.5+k*(1.77*scale),p-dx*5.7-k*(1.25*scale),ankle-dx*4);
            b(ankle-dx*1.75,ankle+dx*2,ankle+dx*4);
            b(p+dx*6-k*(1.3*scale),p+dx*4.3+k*(1.7*scale),p+dx*1.68);
            enamel(ankle,6.3*scale,.76);
            lineTo(ankle,p+k*(.75*scale),3.34*scale,ivory);
        }
        if(key<3744)return;
        Point here=ankle+Point{0,.95*scale};
        Layer keep(c);
        solePath();
        clip();
        if(crossing>.01){
            if(side){
                auto dx=Point{1,0}*scale;
                // The split starts as a fine crease under the ridge,
                // deepening at the toe. Do not sever the upper lobe.
                Point u=ankle+Point{20.9,1.05}*scale;
                band(u,u+dx*7.1,b2+dx*1.7,z,.045,.34,.46,.58);
                fill(ink,crossing*.72);
            } else {
                for(double x:{-6.4,-.55,5.1}) {
                    Point p=ankle+Point{x,2.9}*scale;
                    lineTo(p+Point{.68,-3.35},p+Point{-.35,4.1},1.36*crossing,ink);
                }
                m(z);b(z+Point{6,-.7},b2+Point{5,-1.},b1-Point{3.3,.15});
                stroke(1.02*crossing,ink);
            }
            if(crossing>.5)return;
        }
        int bars=482+4*side;
        for(int j=0;j<event.get(bars);j++) {
            double k=event.v[bars+1+j];
            Point u=here+ex*(k*scale)+sag*std::max(0.,k/17.);
            double sideDir=ey.y>0?1.:-1.;
            auto bot=u+ey*(sideDir*width*.91);
            Point top=u-ey*(sideDir*width*(k<0?.15:.65));
            m(bot);b(mix(bot,top,.33)+ex*(1.1*scale),mix(bot,top,.7),top);
            stroke(.86*scale,ink);
        }
        if(value(off+1)>.45) {
            auto u=mix(b1,b2,.31);
            m(u);b(mix(u,b2,.72),mix(b2,z,.66),z-ex*(2.6*scale));
            stroke(.83*scale,ink);
        }
    }
    void leg(int side){
        int off=Hip+4*side;
        Point hipAt=joint(off),knee=joint(off+1),sole=joint(off+2);
        shaft(4+2*side,hipAt,knee);
        shaft(5+2*side,knee,sole);
        if(hipAt.y&&key>=3669)jointEnd(hipAt,knee-hipAt,4.04*scale);
        if(knee.y&&key>3657)jointEnd(knee,sole-hipAt,(key<3722?4.1:5.)*scale);
        foot(side);
    }

    void fingers(int side) {
        Point wrist=joint(Wrist+side*4),end=joint(Tip+side*4);
        if(!end.y||!wrist.y)return;
        if(style==hip) {
            // Three curled tips are exposed at each crest, in different
            // directions. The free end lies across the upper lobe, and the
            // knuckles stay with the wrist as the pelvis tips.
            Point support=basin(side?11:7);
            auto ex=direction(end-wrist),ey=normal(ex);
            Point tip=end+ex*1.8;
            if(std::hypot(end.x-support.x,end.y-support.y)<11*scale)
                tip=mix(tip,support,.27);
            Point width=ey*(6.9*scale);
            Point join=wrist-ex*(2.6*scale);
            auto finger=[&](double u,double v){
                return mix(join,tip,u)+width*v+ex*(v*(side?.76:1.28)*scale);
            };
            m(finger(.1,-.3));
            b(finger(.05,-.84),finger(.23,-1.14),finger(.72,-.95));
            b(finger(.98,-.91),finger(1.,-.69),finger(.89,-.38));
            b(finger(1.13,-.19),finger(1.13,.15),finger(.95,.31));
            b(finger(1.05,.72),finger(.86,1.06),finger(.62,.96));
            b(finger(.32,.99),finger(.08,.66),finger(.1,.31));
            b(finger(.06,.14),finger(.06,-.16),finger(.1,-.3));
            enamel(mix(wrist,end,.52),9.8*scale,.94);
            for(double v:{-.38,.31}){
                m(finger(.91,v));
                b(finger(.71,v-.16),finger(.51,v-.1),finger(.34,v));
                stroke(1.12*scale,ink);
            }
            return;
        }
        Point d=end-wrist;
        auto ex=direction(d),ey=normal(ex);
        if(style==peek){
            band(wrist,wrist+d*.3,wrist+d*.64,end,1.8,2.7,2.2,.75);
            enamel(mix(wrist,end,.4),8);
            return;
        }
        if(style==fist){
            Point at=mix(wrist,end,.51);
            band(wrist,wrist+d*.21,wrist+d*.31,at,
                 1.96*scale,3.35*scale,4.87*scale,5.91*scale);
            enamel(wrist,9*scale,.84);
            double wx=std::max(6.4*scale,.5*std::hypot(end.x-wrist.x,end.y-wrist.y)),wy=6.8*scale;
            auto local=[&](double x,double y){return at+ex*(x*wx)+ey*(y*wy);};
            m(local(-.9,-.61));
            b(local(-1.1,-1.67),local(.45,-1.34),local(.69,-.87));
            b(local(1.31,-.66),local(1.21,-.1),local(.96,.27));
            b(local(1.31,1.08),local(.1,1.37),local(-.45,.88));
            b(local(-1.06,.82),local(-1.19,.22),local(-.9,-.61));
            enamel(at,wx*1.5,.92);
            int first=474+side*4;
            for(int j=1;j<=event.get(first);j++){
                auto p=at+ey*event.v[first+j];
                m(p-ex*(wx*.55));
                b(p-ex*1.1+ey*scale,p+ex*(wx*.5)+ey*scale,p+ex*wx);
                stroke(1.08*scale,ink);
            }
            return;
        }
        // Preserve the inner gap of the edge-on hand at attention and
        // let the four shafts fan apart on the subsequent knee bends.
        for(int j=0;j<4;j++){
            int at=410+side*32+j*8;
            if(!event.v[at+1])continue;
            auto place=[&](int k){
                if(from.v[at+1]&&to.v[at+1])return pt(at+2*k);
                return wrist+event.at(at+2*k)-event.at(8+2*(Wrist+side*4));
            };
            auto start=place(0),mid=place(1),low=place(2),tip=place(3);
            double w=std::max(.64,1.18*scale);
            band(start,mid,low,tip,1.22*w,1.12*w,w,.45*w,12);
            enamel(mix(mid,low,.5),14*scale,.72);
        }
        Point n=ey*((style==edge?4.0:5.65)*scale),u=ex*(5.1*scale);
        m(wrist-u*.46);
        b(wrist-u*.87-n*.6,wrist-n,wrist+u-n);
        b(wrist+u*1.2-n*.13,wrist+u*.77+n*.68,wrist+u+n);
        b(wrist+n,wrist-u*.78+n*.54,wrist-u*.46);
        enamel(wrist,7*scale,.8);
    }
    void arm(int side) {
        int index=Shoulder+4*side;
        auto start=joint(index),elbow=joint(index+1),end=joint(index+2);
        shaft(2*side,start,elbow);
        shaft(2*side+1,elbow,end);
        if(start.y&&key>=3669)jointEnd(start,elbow-start,3.79*scale);
        if(elbow.y&&key>=3667)jointEnd(elbow,end-start,4.2*scale);
        if(end.y&&key>3661&&style!=fist&&style!=hip)jointEnd(end,end-elbow,3.68*scale);
        fingers(side);
    }

    void paint() {
        if(!from.present())return;
        Layer keep(c);
        if(key<=3685) {
            // The camera sees only two narrow strips before the heads
            // clear the stone. Hands never pass through its front face.
            if(lane<2)cairo_rectangle(c,-1,0,206.5,360);
            else cairo_rectangle(c,265,0,224,360);
            clip();
        }
        int near=nearLeg(0)?0:1;
        bool lifted=(key>=3846&&key<=3853)||(key>=3862&&key<=3868)||key>=3974;
        bool gripping=style==hip||style==grip;
        leg(1-near);
        if(!lifted)leg(near);
        if(!gripping){arm(0);arm(1);}
        backbone();
        pelvis();
        collar();
        chest();
        if(gripping){arm(0);arm(1);}
        if(lifted)leg(near);
        face();
    }
};

inline void paint(cairo_t* ctx,const Book& book,const Cue& cue,int mask=15,bool flat=false) {
    // Reveal the inner couple behind the reaching hands of the outer two.
    for(int lane:{1,2,0,3})if(mask&(1<<lane))Dancer(ctx,book,cue,lane,flat).paint();
}
} // namespace quartet
