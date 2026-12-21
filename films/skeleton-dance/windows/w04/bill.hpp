#pragma once
#include "look.hpp"

namespace wood {

// A continuous hook and return. The throat of the opening is cut into
// the bill, so the lower edge cannot drift off as a second mouth.
inline Edge bill(int k) {
    switch(k) {
    case 865:
        return Edge(228,165).c(230,155,236,155,240,159)
            .c(239,166,247,172,240,180).to(236,178)
            .c(243,175,236,159,228,165);
    case 866:
        return Edge(242,156).c(244,146,249,146,254,151)
            .c(258,154,258,163,260,171).c(256,170,252,167,252,164)
            .c(255,165,256,166,255,161).c(253,155,247,153,242,156);
    case 867:
        return Edge(256,149).c(259,142,266,141,271,144)
            .c(272,153,273,166,273,170).c(272,173,265,171,264,167)
            .to(267,168).c(267,162,267,154,265,150).to(256,149,-1.4);
    case 868:
        return Edge(272,141).c(273,134,284,130,289,138)
            .c(289,145,287,157,285,162).c(280,162,279,159,278,155)
            .to(282,158).c(288,143,282,137,272,141);
    case 869:
        return Edge(288,152).c(288,144,292,140,298,144)
            .c(304,148,293,168,288,164).c(285,162,286,155,288,152)
            .c(289,168,295,156,295,150).to(288,152);
    case 870:
        return Edge(312,163).c(313,152,323,151,324,161)
            .c(319,162,315,172,309,172).c(305,171,307,162,312,158)
            .c(307,171,311,170,318,162).to(312,163,.71);
    case 871:
        return Edge(346,169).c(346,158,337,160,331,162)
            .c(329,167,318,170,317,178).c(320,180,324,179,328,177)
            .to(322,176).c(326,170,338,164,346,169);
    case 872:
        return Edge(341,164).c(343,157,340,154,337,157)
            .c(336,162,329,170,328,175).to(331,173)
            .c(335,167,336,163,341,164);
    case 873:
        return Edge(282,134).c(283,130,288,131,290,133)
            .c(286,136,283,145,282,156).to(277,153)
            .c(281,148,284,137,282,134);
    case 894:
        return Edge(258,147).c(259,139,266,137,271,143)
            .c(271,151,279,164,271,170).c(268,169,265,165,265,161)
            .to(269,164).c(271,151,266,144,258,147);
    case 896:
        return Edge(244,158).c(245,150,253,147,257,153)
            .c(257,159,263,166,261,174).c(258,172,254,167,253,163)
            .to(257,168).c(256,159,252,154,244,158);
    case 898:
        return Edge(225,164).c(225,157,231,154,237,158)
            .c(236,163,241,171,242,180).c(236,176,232,172,231,169)
            .to(237,173).c(236,168,230,164,225,164);
    case 900:
        return Edge(212,179).c(213,173,219,170,222,175)
            .c(224,179,229,187,227,192).c(224,192,219,185,218,182)
            .to(225,188).c(222,181,217,178,212,179);
    case 907:
        return Edge(209,169).c(208,162,216,160,220,164)
            .c(221,169,228,178,230,183).c(224,182,221,180,218,176)
            .to(224,178).c(220,172,214,169,209,169);
    case 908:
        return Edge(205,160).c(206,151,216,152,219,156)
            .c(220,161,234,172,224,178).c(220,178,215,176,214,173)
            .c(218,174,223,177,222,172).c(217,162,213,159,205,160);
    case 909:
        return Edge(201,155).c(200,148,208,145,213,150)
            .c(214,157,226,166,220,172).c(218,175,212,173,210,169)
            .c(213,170,218,172,217,169).c(212,159,208,150,201,155);
    case 910:
        return Edge(194,149).c(195,141,204,139,208,144)
            .c(208,151,220,165,213,170).c(208,171,203,168,204,163)
            .c(206,165,211,167,210,162).c(205,150,201,148,194,149);
    case 912:
        return Edge(192,143).c(193,134,201,134,205,140)
            .c(206,145,217,161,212,164).c(208,165,204,164,203,158)
            .c(210,163,210,158,208,155).c(203,145,200,143,192,143);
    case 960:
        return Edge(202,160).c(202,152,207,150,212,154)
            .c(216,156,222,164,220,171).c(218,175,210,176,212,163)
            .c(214,172,217,173,218,169).c(218,163,211,158,202,160);
    case 962:
        return Edge(211,175).c(211,167,215,162,220,164)
            .c(224,167,231,172,228,177).c(227,181,222,181,221,179)
            .to(225,177).c(223,173,216,173,211,175);
    case 964:
        return Edge(226,188).c(224,184,222,177,226,172)
            .to(231.2,170.1).to(235,179).c(231,180,228,185,226,188);
    case 1047:
        return Edge(225,186).c(221,176,229,172,235,171)
            .to(237,178).c(233,178,227,182,225,186);
    case 1048: case 1049: {
        double y=k==1049?-1.:0.;
        return Edge(216,179+y).c(212,170+y,219,166+y,226,165+y)
            .c(231,169,234,172,230,177).c(228,181,223,184,220,178)
            .c(223,180,227,180,228,174).c(225,172+y,219,174+y,216,179+y);
    }
    default: {
        double x=k==966?246.4:k==990?245.7:k==991?245.6:k==992?245.3:
                 k==1040?244.:245.;
        double y=k==966?203.4:k>=1039?202.1:(k==993||k==992?200.2:201.);
        double w=k==966?5.2:4.92;
        return Edge(x,y).to(x-w,y-8,.3).to(x,y-19).to(x+w,y-8).to(x,y,k==966?-.53:.3);
    }
    }
}

// The dark line runs inside the opening almost to the hook on a call.
// It folds back along the same edge as the neck contracts.
inline Edge gape(int k){
    switch(k){
    case 865:return Edge(231,163).to(236,174,-1.2);
    case 866:return Edge(248,154).to(255,165,-1.7);
    case 867:return Edge(263,149).to(266,167,-.5);
    case 868:return Edge(281,140).to(282,157,-1.2);
    case 894:return Edge(265,147).to(269,164,-1.1);
    case 896:return Edge(250,157).to(257,168,1.);
    case 898:return Edge(231,166).to(237,174,.9);
    case 900:return Edge(218,181).to(225,189,.48);
    case 907:return Edge(216,170).to(224,178,.94);
    case 908:return Edge(212,160).to(221,173,.4);
    case 909:return Edge(205,154).to(216,169,.1);
    case 910:return Edge(200,149).to(209,164,.86);
    case 912:return Edge(197,143).to(208,159,.52);
    case 960:return Edge(209,159).to(216,170,-.47);
    default: {auto p=bill(k).start;return Edge(p.x,p.y).to(p.x,p.y);}
    }
}

inline void Expression::draw(const Beat& time) {
    auto a=gaze(time.a),b=gaze(time.b);
    double u=time.follow();
    auto far=a.l,near=a.r,farNext=b.l,nearNext=b.r;
    if(time.a==872 && time.b==873 && u>0.) {
        // Hide the receding eye before the opposite thin wedge appears.
        // The bill passes behind the nape, not across it.
        if(u<.5){
            aperture(far,Lid::shut(331,149,-9),u*2.);
            move(333,154);curve(339,153,341,157,338,161);
            curve(335,161,334,165,331,167);close();
        }else{
            aperture(Lid::shut(289,141,52),nearNext,2.*u-1.);
            move(282,141);curve(279,137,286,133,288,136);
            curve(285,138,284,141,282,146);close();
        }
        if(std::abs(u-.5)>.05)fillEdge(flat?0xdddddd:0xf6c47e,1.,black);
        else cairo_new_path(c);
        return;
    }
    if(time.a==870 && time.b==871 && u>0.){
        // The hooked bill rotates out of the face plane. Two corners
        // of one bent opening pass over the foreshortened eye.
        aperture(far,farNext,u);
        if(u<.47)aperture(near,Lid::shut(338,152,2.),1.81*u);
        Edge across=Edge(337,165).c(336,156,330,155,325,158)
            .c(319,164,312,176,317,177).c(322,178,326,175,329,173)
            .to(321,174).c(324,169,331,162,337,165);
        if(u<.5){
            auto point=Edge(321,163).c(321,155,316,154,313,158)
                .c(311,163,306,172,310,172).c(313,173,316,170,319,166)
                .to(311,169).c(314,165,317,161,321,163);
            Beat early=time;early.t=2.*u;
            trace(*this,point,across,early);
        }else{
            Beat late=time;late.t=2.*u-1.;
            trace(*this,across,bill(871),late);
        }
        close();fillEdge(flat?0xdddddd:0xf6c47e,1.,black);
        return;
    }
    // The far eye is occluded by the bridge as the bill comes round.
    // The lower lip folds in under the near side. A very short edge
    // remains visible to the right of the point on the three-quarter pose.
    double fold=lerp(time.a==964?1.:0.,time.b==964?1.:0.,u);
    if(fold>0.){
        Point at=mix(bill(time.a).start,bill(time.b).start,u);
        Layer rim(c);
        shift(at.x+6.5,at.y-6.);
        scale(fold,fold);
        move(-2.25,1.84);curve(-1.3,.1,-.48,-1.16,.42,-1.67);
        line(2.69,.11);curve(1.35,1.5,-.49,1.88,-2.25,1.84);
        close();fillEdge(flat?0x999999:0xd89452,.65,black);
    }
    bool cheek=time.a==964;
    if(!cheek)aperture(far,farNext,u);
    auto left=bill(time.a),right=bill(time.b);
    {
        auto gl=gape(time.a),gr=gape(time.b);
        Point d=mix(gl.end-gl.start,gr.end-gr.start,u);
        if(std::hypot(d.x,d.y)>1.){
            trace(*this,gl,gr,time);
            double w=lerp(time.a>=908 && time.a<=912?3.35:2.67,
                          time.b>=908 && time.b<=912?3.35:2.67,u);
            stroke(w,black);
            auto S=mix(gl.start,gr.start,u),E=mix(gl.end,gr.end,u);
            Point inside=normal(E-S)*-3.4;
            poly({S,E,E+inside,S+inside});fill(black);
        }
        trace(*this,left,right,time);
        close();
        double top=std::min(mix(left.start,right.start,u).y,
                            lerp(a.r.y,b.r.y,u)+3.);
        Gradient wash(0,top-3,0,top+21);
        wash.at(0,0xffebaf);wash.at(.55,0xf7c77f);wash.at(1,0xde8e4d);
        if(flat)fillEdge(0xd8d8d8,1.,black);else fillEdge(wash,1.,black);
    }
    if(cheek)aperture(far,farNext,u);
    aperture(near,nearNext,u);
}
} // namespace wood
