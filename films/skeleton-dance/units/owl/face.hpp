#pragma once
#include "gaze.hpp"

namespace owl {

// Observed face landmarks. Coordinates are on the original camera. The
// nearer lid, far lid and both pupils have their own shapes and axes.
// The two last columns control the exposed length and width of the bill.
struct MaskPose {
    struct Mark {
        double key, x,y,w,h, u,v,r,s, a,b,c,d, e,g, j,k, width,length;
    };
    static constexpr Mark marks[]={
        {550,215,161,29,39,244,162,31,40, 231.5,181,7.1,13.1,259.7,181.5, 243,190,12,19},
        {552,214,163,29,37,242,163,27,38, 230,182,6.9,11.5,255.6,182, 241,190,11,18},
        {554,219,164,25,34,244,165,24,34, 232,181,6.,10.7,256,182, 244,188,10,17},
        {556,221,166,23,31,244,167,22,30, 234,182,5.4,9.3,255,182, 244,188,10,15},
        {558,226,167,20.4,29,247,167,19.6,29, 237.3,181,4.36,8.23,255.6,181, 246,187,9.6,15},
        {575,226.5,167,20,29,247,167,19.7,29, 237.4,181,4.29,8.1,256.1,181, 246,186,9.4,16},
        {577,228,162,20.6,29,249,164,18.7,26.5, 239.6,177,4.7,8.1,257.9,177, 248.5,182,9.6,15},
        {579,230,158,20.8,28.4,251,160,18,26.1, 241.4,173.6,4.6,8.7,259.3,173, 250.5,178.1,9.6,15},
        {581,231.8,153,19.9,27.4,251.9,155,17.3,25., 242.4,168.7,4.8,9.,261.,168, 251.1,174.,9.3,14.6},
        {583,233.6,148.,20.9,27.4,255.,150.,14.7,24.,245.,162.,4.6,8.6,262.,162., 253.,167.,9.45,14.6},
        {585,233.5,142.,20.6,28.,255,145.,13.5,22.7,245.5,157.2,4.6,7.9,262.,156., 254.,161.5,9.8,14.6},
        {587,233.,138.,23.,27.,256.6,142.,13.9,21.6,247.,151.6,4.8,7.65,263.6,152.4, 255.2,157.,10.,14.4},
        {589,234.,133.,22.7,28.,257.5,137.6,13.2,20.8,249.2,146.2,4.85,8.6,265.1,147.5, 256.5,151.9,10.,14.1},
        {590,236.6,129.45,22.9,26.5,259.,132.,12.5,20.,251.9,143.2,4.45,8.62,265.6,142.4, 258.36,144.4,10.7,12.2},
        {598,236.6,129.45,22.9,26.5,259.,132.,12.5,20.,251.9,143.2,4.45,8.62,265.6,142.4, 258.36,144.4,10.7,12.2},
        {599,237.,133.,22.,27.,259.6,135.5,12.3,19.5,252.,145.3,4.6,8.31,266.,145.3, 260.,149.6,10.7,12.3},
        {601,240.,139.,22.1,25.,262.4,142.,10.6,19.,254.7,151.9,4.56,8.06,267.8,151.2, 262.3,156.8,11.6,11.6},
        {603,244.6,148.2,22.,25.,266.,151.,10.9,17.6,258.,161.,4.55,7.85,271.,161., 266.2,165.5,12.6,11.},
        {605,247.9,161.4,21.5,23.4,268.,162.9,10.2,17.3,261.,171.8,4.16,7.34,273.,171.4, 269.,177.2,12.6,10.7},
        {606,248.1,165.,21.7,24.25,268.4,166.5,10.5,16.44,261.9,176.2,4.12,7.35,273.2,174.9, 269.9,180.4,12.95,10.2},
        {639,248.1,165.,21.7,24.25,268.4,166.5,10.5,16.44,261.9,176.2,4.12,7.35,273.2,174.9, 269.9,180.4,12.95,10.2},
        {640,242.7,164.6,21.,26.9,265.1,166.4,11.95,21.3,256.5,177.9,4.5,8.7,271.,177.1, 265.9,181.9,10.,15.2}
    };
    double f,turn,call,point,fluff;
    double value(double Mark::*v)const{
        auto it=marks,end=marks+std::size(marks);
        while(it+1!=end&&it[1].key<=f)++it;
        if(it+1==end||f<=it->key)return it->*v;
        auto keyAt=[&](int i){return Key{it[i].key,it[i].*v};};
        double dt=it[1].key-it->key,u=(f-it->key)/dt;
        double v0=it==marks?0:tangent(keyAt(-1),keyAt(0),keyAt(1));
        double v1=it+2>=end?0:tangent(keyAt(0),keyAt(1),keyAt(2));
        return lerp(it[0].*v,it[1].*v,ease(u))+dt*u*(1.-u)*(v0*(1.-u)-v1*u);
    }
    explicit MaskPose(const Glance& g):f(g.f),turn(range(f,576,591)),
        call(track(f,{{600,0},{601,.26},{602,.63},{603,.77},{605,.95},{606,1.}})),
        point(range(f,639,640)),fluff(g.exhale){}
};

struct Face: Brush,MaskPose {
    const Direction& style;
    static constexpr Color black=0x090820;
    Face(cairo_t* cr,const Glance& g,const Direction& d):Brush(cr),MaskPose(g),style(d){}
    void sockets(bool far) {
        const double nearTurn=call*(1.-point);
        double left=value(far?&Mark::u:&Mark::x)+(far?-.24:.27)*fluff;
        const double atTop=window(f,587.,590.,598.,605.);
        double top=value(far?&Mark::v:&Mark::y)-(far?4.47:5.61)*fluff;
        double width=value(far?&Mark::r:&Mark::w)+(far?.45:-1.15)*fluff;
        double height=value(far?&Mark::s:&Mark::h)+(far?.6:1.07)*fluff;
        if(!far){
            width+=.78*nearTurn;
            top+=.29*nearTurn;
        }
        auto lid=[&]{
            Layer socket(c);shift(left,top);scale(width,height);
            if(!far){
                double attention=.25-.11*nearTurn-.063*point;
                move(attention,0);
                curve(.30,-.026,.78,.219-.052*nearTurn,.919,.293-.048*nearTurn);
                curve(.97,.419,1.01,.67,.82+.061*nearTurn,.818);
                curve(.71+.19*nearTurn,.988,.43+.24*nearTurn,1.105,.25+.16*nearTurn,.93);
                curve(.013+.06*nearTurn,.806,-.02,.612,.028,.331-.041*nearTurn);
                curve(.072,.154,.16-.10*nearTurn,.03,attention,0);close();
            } else {
                move(.019,.312-.091*turn);
                curve(.19,.222-.03*turn,.48-.28*turn,.061,.693-.397*turn+.12*point,.015);
                curve(.84-.28*turn,-.028,.999,.24,1.009,.48);
                curve(1.043,.788,.781,.99,.51+.24*turn,.989);
                curve(.166+.051*turn,1.03,.017,.81,.019,.312-.091*turn);close();
            }
        };
        lid();
        Gradient honey(left,top,left+width*.27,top+height);
        honey.at(0,0xffefb4);honey.at(.62,0xffdf9b);honey.at(1,0xe3bd84);
        if(style.flat)fillEdge(0xe0e0e0,1.02,black);else fillEdge(honey,1.08,black);
        lid();clip();
        double px=value(far?&Mark::e:&Mark::a)-(far?.47:.31)*fluff;
        double py=value(far?&Mark::g:&Mark::b)-(far?5.1:5.5)*fluff;
        if(!far){px+=-.21+.31*fluff;py+=.2+.34*atTop+.25*fluff;}
        else {px+=.48*(1.-turn)+.43*nearTurn;py+=.12*(1.-turn);}
        double rx=far?width*(.219+.044*turn):value(&Mark::c)*(.95-.052*atTop);
        double ry=far?height*(.269+.051*turn):value(&Mark::d)*.944;
        if(far&&f<558.){
            rx+=track(f,{{550,.1},{552,1.0},{554,0}});
            ry+=track(f,{{550,2.45},{552,2.},{554,1.1},{558,0}});
        }
        // On each answer the near pupil straightens as the side feathers lift.
        double angle=far?lerp(9.,-12.,turn)-3.4*nearTurn+18.*point:
                         lerp(6.,-2.,turn)-14.75*nearTurn+11.25*fluff+6.*point;
        oval(px,py,rx,ry,angle);fill(black);
        // A small wedge still cuts each pupil at 550. The farther one
        // reaches deeper. Both are gone on the next change of scale.
        if(style.glints&&f<552.){
            double reach=1.-range(f,550.,552.);
            move(left-1.,py-4.4*reach);
            line(px-rx+(far?4.35:3.)*reach,py);
            line(left-1.,py+3.8*reach);
            close();fill(style.flat?0xe0e0e0:0xffe5ac,reach);
        }
    }
    void beak(){
        const double open=call*(1.-point);
        const double degree=turn*(1.-.55*point);
        Layer wipe(c);
        shift(value(&Mark::j)-.56*fluff,value(&Mark::k)-4.77*fluff);
        const double sx=value(&Mark::width)/12.;
        const double sy=(value(&Mark::length)+1.55*(1.-call))/13.;
        scale(sx,sy);
        auto q=[&](Point front,Point side,Point calling){
            return mix(mix(front,side,degree),calling,open);
        };
        const Point hinge=q({-5.68,6.7},{-3.9,6.9},{-3.35,7.31});
        const Point bridge=q({0,-.8},{.41,-.72},{2.21,-.47});
        const Point pointOfBill=q({.29,13.},{6.57,12.45},{7.27,12.83});
        // The lower edge shares the hinge and the returning end of the
        // hook. Both sides of the lip fold into that same chord on closure.
        if(open>.016){
            Layer jaw(c);
            Point back=hinge+Point{-.32,.12};
            Point corner=pointOfBill+Point{.09,-.52};
            auto lip=[&](double u,double depth){
                return mix(back,corner,u)+Point{0,depth*open};
            };
            Point chin=lip(.36,8.2);
            m(back);
            b(lip(-.06,4.7),lip(.11,9.),chin);
            b(lip(.65,6.9),lip(1.,2.5),corner);
            b(lip(.83,.9),lip(.59,5.1),lip(.41,5.35));
            b(lip(.26,5.7),lip(.13,2.55),lip(.16,-.7));
            close();
            Gradient lower(back.x,back.y,chin.x,chin.y);
            const double forward=1.-range(f,604.,606.);
            lower.at(0,0xe8a663);
            lower.at(.55,blend(blend(0x986139,0xcb8a56,fluff),0xe4a466,forward));
            lower.at(1,blend(blend(0x6e493a,0xa16c47,fluff),0xcf8d5a,forward));
            if(style.flat)fill(0x999999);else fill(lower);
        }
        // The upper ridge has a hook. Its lower contour curves into the
        // opening, with a thin vertical return at the free end.
        m(hinge);
        b(q({-4.,5.5},{-2.3,5.1},{-2.3,4.1})+Point{-1.45*point,-1.1*point},
          q({-1.34,2.06},{-.36,2.32},{.06,.22})+Point{-2.*point,-1.5*point},bridge);
        b(q({1.55,2.3},{4.77,1.31},{6.37,.93}),
          q({4.,4.77},{7.6,3.14},{8.03,6.06}),
          q({5.7,6.6},{7.14,8.2},{7.79,10.42}));
        b(q({4.,8.54},{7.,10.3},{7.77,11.72}),
          q({1.76,11.71},{6.8,11.8},{7.47,12.13}),pointOfBill);
        b(q({-1.,12.},{4.86,10.22},{4.7,9.81}),
          q({-4.68,8.74},{.17,8.46},{1.76,7.42}),hinge);
        close();
        Gradient wash(-.7,-.4,1.,12.9);
        wash.at(0,0xffebaf);wash.at(.55,0xf7c77f);wash.at(1,0xde8e4d);
        if(style.flat)fillEdge(0xd8d8d8,.96,black);else fillEdge(wash,.97,black);
    }
    void draw(){
        if(!style.eyes)return;
        {Layer keep(c);sockets(true);}
        if(style.bird)beak();
        {Layer keep(c);sockets(false);}
    }
};
} // namespace owl
