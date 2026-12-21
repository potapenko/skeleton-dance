#pragma once
#include "gesture.hpp"

namespace wood {

inline bool revolving(int k) {return k>=868 && k<=873;}

// Ear tufts and the back of the skull. Begin below the left temple,
// end below the right. The actual turnaround exposes the back of the
// skull for two drawings. Its far tuft comes round before the beak.
inline Edge crown(int k) {
    switch(k) {
    case 865:
        return Edge(235,174).c(232,158,239,148,254,141)
            .c(255,134,259,129,268,128).c(265,132,263,136,264,139)
            .c(278,137,289,165,302.5,149).c(301.5,161,295,162,285,171);
    case 866:
        return Edge(253,174).c(248,153,258,138,280,135)
            .c(282,128,289,124,298,124).c(293,126,290,131,292,137)
            .c(303,144,306,154,319,149).c(314,161,305,155,306,168);
    case 867:
        return Edge(264,162).c(264,143,276,130,298,131)
            .c(302,126,307,124,315,124).c(309,126,309,132,310,136)
            .c(315,142,319,143,323,158).to(333,156,1.3)
            .c(328,170,320,161,316,176);
    case 868:
        return Edge(281,161).c(278,140,297,123,322,128)
            .c(328,125,332,125,338,127).c(330,128,330,132,330,136)
            .c(339,142,337,161,350,153).c(344,166,338,159,330,172);
    case 869:
        return Edge(284,149).c(283,138,292,132,303,128)
            .c(304,120,309,115,320,114).c(315,118,313,122,315,128)
            .c(329,128,332,147,349,140).c(348,150,340,151,339,153)
            .c(339,161,335,167,331,172);
    case 870:
        return Edge(282,150).to(291,131,1.3)
            .c(290,126,293,115,301,114).c(298,124,301,129,308,128)
            .c(318,125,331,139,342,124).c(343,132,339,137,335,139)
            .c(345,151,337,167,331,172);
    case 871:
        return Edge(284,157).to(284,145,.6)
            .c(278,138,280,127,287,125).c(286,130,286,134,289,136)
            .c(299,126,312,134,321,116).c(325,121,325,127,324,131)
            .c(343,139,344,168,323,178);
    case 872:
        return Edge(284,162).to(283,144,-1.6)
            .c(278,137,280,127,286,122).c(286,128,287,130,289,134)
            .c(301,123,317,135,325,118).c(329,120,328,129,325,133)
            .c(340,143,341,165,331,175);
    case 873:
        return Edge(279,157).c(276,145,293,126,308,127)
            .c(307,121,310,118,317,116).c(316,122,316,127,320,131)
            .c(333,135,331,147,344,138).c(344,148,337,148,337,150)
            .c(339,159,336,167,332,172);
    case 894:
        return Edge(267,166).c(261,144,281,131,297,130)
            .c(297,124,301,119,307,118).c(304,124,305,130,308,135)
            .c(323,143,318,159,336,152).c(332,165,320,160,314,174);
    case 896:
        return Edge(254,169).c(249,149,267,136,284,138)
            .c(287,133,293,128,299,128).c(295,134,294,139,297,144)
            .c(310,155,304,162,322,155).c(317,168,308,163,302,177);
    case 898:
        return Edge(233,173).c(228,156,247,145,261,143)
            .c(262,137,266,133,274,133).c(271,139,272,144,274,147)
            .c(290,153,285,166,302,157).c(300,170,290,165,288,178);
    case 900:
        return Edge(221,181).c(218,166,229,156,244,155)
            .c(245,150,247,145,257,142).c(253,148,253,153,258,156)
            .c(270,163,272,168,285,160).c(282,171,278,170,271,178);
    case 907:
        return Edge(220,178).c(215,161,225,152,242,147)
            .c(242,141,248,136,257,134).c(253,138,252,142,254,145)
            .c(270,154,266,165,281,156).c(280,169,271,164,270,176);
    case 908:
        return Edge(217,173).c(211,152,226,140,244,141)
            .c(247,134,252,132,257,133).c(253,136,252,139,255,143)
            .c(264,151,267,165,276,152).c(281,164,266,167,266,176);
    case 909:
        return Edge(213,174).c(207,154,215,136,238,133)
            .c(239,128,243,125,249,124).c(247,131,248,136,250,139)
            .c(263,147,257,159,275,150).c(272,163,264,159,259,173);
    case 910:
        return Edge(211,169).c(200,148,208,133,232,128)
            .c(232,122,237,118,242,117).c(239,124,242,128,244,131)
            .c(259,141,255,156,269,146).c(267,157,260,157,253,163);
    case 912:
        return Edge(210,164).c(199,142,205,131,229,125)
            .c(229,119,234,114,240,114).c(236,118,236,123,239,127)
            .c(253,136,248,150,266,141).c(263,153,257,152,250,157);
    case 960:
        return Edge(210,171).c(207,153,217,143,233,135)
            .c(231,131,232,126,239,124).c(239,130,239,133,242,135)
            .c(262,139,259,155,274,145).c(272,154,265,157,262,165);
    case 962:
        return Edge(213,177).c(213,162,215,153,224,147)
            .c(222,139,228,132,235,131).c(231,136,232,140,235,144)
            .c(255,138,260,163,271,144).c(275,153,267,156,265,170);
    case 964:
        return Edge(217,181).to(223,160,1.7)
            .c(220,154,220,147,225,143).c(225,149,227,152,231,154)
            .c(254,146,258,164,272,152).c(275,162,268,162,270,175);
    case 966:
        return Edge(217,181).to(220,172,.22)
            .c(215.45,167,217.55,154,222.8,153).c(223.8,158,225,161,228,164)
            .c(250,156.45,259.5,171.1,270.1,153.2).c(275,158,272.3,169,271,172).to(273,178);
    case 990:
        return Edge(217,181).to(221,171,.66)
            .c(219,161,220,152,225,151).c(225,157,226,161,231,164)
            .c(247,160,255,170,275,154).c(273,163,268,169,272,175);
    case 992:
        return Edge(216,179).to(223,168).c(223,161,229,151,238,147)
            .c(235,152,235,157,235,162).c(248,158,255,169,280,155)
            .c(276,164,271,168,267,175);
    case 991: {
        return Edge(216,179).to(220,168)
            .c(220,159,225,150,233,147).c(231,151,230,157,231,161)
            .c(248,163,255,168,278,155).c(277,162,271,168,268,175);
    }
    case 993: case 994:
        return k==993?
            Edge(217,179).c(219,167,228,159,248,151)
                .c(246,155,238,159,236,163).c(248,157,258,167,268,163)
                .c(276,160,283,160,287,161).c(283,164,273,166,269,172):
            Edge(218,179).c(218,168,230,162,251,154)
                .c(247,158,241,162,237,164).c(246,160,260,167,270,164)
                .c(276,163,283,160,286,160).c(282,166,277,166,272,172);
    case 1039:
        // The right tuft flattens beneath the two middle twigs. It
        // springs back only after the small diamonds clear the wing.
        return Edge(215,181).c(216,167,221,158.6,247.05,148.32)
            .c(245.85,153.4,242.8,155.8,239,158.4).c(247,157,256,160,263,161.7)
            .to(279.8,158.5,-.58)
            .c(275,164,269,165,264,170);
    case 1040: case 1041:
        // The upper tuft meets the innermost finger on the long
        // projection. A small triangle of disc remains under the shaft.
        return Edge(214,181).c(215,167,218,154,k==1041?250.:245.5,k==1041?145.3:144.85)
            .c(245,149,240,152,236,154.35).c(245,152,255,156,266,155)
            .to(k==1041?280:279,k==1041?155:152,-.6)
            .c(273,161,269,162,263,168);
    case 1047:
        return Edge(218,174).c(219,163,229,157,236,155)
            .c(239,150,244,146,250,145).to(245,153)
            .c(261,150,265,164,281,154).c(278,163,273,164,267,169);
    default:
        return Edge(214,177).c(217,156,231,151,244,147)
            .c(247,142,251,139,257,138).c(254,141,253,144,253,148)
            .c(266,149,271,168,287,157).c(282,166,280,167,274,174);
    }
}

// Work back under the jaw. Leave sky visible between the ruff and
// the shoulders. Do not attach the free ends to the chest.
inline Edge head(int k) {
    auto edge=crown(k);
    switch(k) {
    case 867:
        return edge.to(309,182).to(285,179).to(267,175).to(264,162);
    case 868:
        return edge.plume(334,174,328,177,-.3,-.5)
            .plume(332,180,322,182,.1,-.7).plume(324,185,310,183,.46,-1.)
            .plume(311,189,302,178,.32,-.7).plume(293,181,294,173,.7,.4)
            .plume(279,172,286,168,-1.64).plume(271,162,281,161,-2.);
    case 869:
        return edge.plume(337,175,330,177).plume(334,179,324,181)
            .plume(329,186,316,182,-1.,-.63).plume(318,188,308,181)
            .plume(305,187,301,179).plume(297,183,295,176)
            .plume(290,181,291,174).plume(282,175,288,169,-1.)
            .plume(274,164,284,162,-2.).plume(273,156,282,156,-1.4)
            .plume(277,146,285,148,-.85);
    case 870:
        return edge.plume(336,180,325,181,-.49)
            .plume(327,185,316,183,-.7).plume(318,188,307,181)
            .plume(305,187,299,177).plume(290,181,292,175)
            .plume(282,177,287,173,-.55).plume(276,169,285,166,-.6)
            .plume(271,156,282,159,-2.9).plume(273,147,282,150,-1.5);
    case 871:
        return edge.plume(330,180,319,181).plume(322,185,311,182,-1.)
            .plume(309,188,303,178).plume(294,182,296,175,-.34)
            .plume(283,175,291,170,-1.7).plume(277,165,285,163,-1.6)
            .plume(278,152,284,157,-1.1);
    case 872:
        return edge.plume(335,178,321,179).plume(322,185,314,182)
            .plume(315,186,306,180).plume(301,184,300,178)
            .plume(294,182,296,176).plume(284,181,289,174,-1.)
            .plume(276,171,284,169,-1.27).plume(273,159,284,162,-2.);
    case 873:
        return edge.plume(338,174,329,177,-.2).plume(333,180,321,181,-.3)
            .plume(320,186,306,178,-1.).plume(304,184,297,179)
            .plume(294,181,294,176).plume(285,178,289,172)
            .plume(274,170,283,166,-1.).plume(271,154,279,157,-2.);
    case 910:
        return edge.plume(264,164,252,170,-.52,-1.)
            .plume(258,173,242,173,-.1,-.92).plume(242,173,240,173).plume(235,178,233,173)
            .plume(228,180,228,174).plume(215,181,220,174)
            .plume(205,175,214,170,-1.6);
    case 912:
        return edge.plume(259,156,251,161)
            .plume(261,162,246,166,.07).plume(250,173,236,169,-.42,-.45)
            .plume(238,176,229,171).plume(221,178,224,170,-1.)
            .plume(211,176,215,167,-2.).plume(200,166,210,164,-1.9);
    default: {
        Point p=mix(edge.start,edge.end,.5);
        edge.to(p.x,p.y+22.);
        return edge;
    }
    }
}

// A tuft must keep its own root and tip even when the number of
// feathers under the chin changes. Split the four anatomical spans
// before any arc correspondence across the turn.
inline void turn(Brush& d,const Beat& t) {
    auto lower=[](int k) {
        auto e=head(k);
        size_t n=crown(k).arcs.size();
        e.start=e.arcs[n].p;
        e.arcs.erase(e.arcs.begin(),e.arcs.begin()+n);
        e.to(crown(k).start.x,crown(k).start.y);
        return e;
    };
    auto upper=[](int k){
        Edge e=crown(k);
        if(k==993 || k==994 || (k>=1039 && k<=1041)){
            // On the gust the left tuft runs on from the cheek. The
            // opposite crest uses two arcs between the projecting tips.
            auto p=e.arcs.front();
            e.arcs[0]=p.slice(.48,1.);
            e.arcs.insert(e.arcs.begin(),p.slice(0.,.48));
        }
        return e;
    };
    auto a=upper(t.a),b=upper(t.b);
    auto span=[](const Edge& e,size_t i,size_t j){
        Edge q(e.arcs[i].p.x,e.arcs[i].p.y);
        q.arcs.assign(e.arcs.begin()+i,e.arcs.begin()+j);
        q.end=q.arcs.back().q;
        return q;
    };
    auto end=[](int k)->size_t {
        return (k==867 || k==993 || k==994 || (k>=1039 && k<=1041))?5:4;
    };
    trace(d,span(a,0,3),span(b,0,3),t);
    trace(d,span(a,3,end(t.a)),span(b,3,end(t.b)),t,false);
    trace(d,span(a,end(t.a),a.arcs.size()),span(b,end(t.b),b.arcs.size()),t,false);
    trace(d,lower(t.a),lower(t.b),t,false);
    d.close();d.fill(white);
}

inline Edge stem(int k) {
    if (revolving(k))
        return Edge(294,172).to(301,176).to(292,191).to(284.5,187);
    if (k==867)
        return Edge(283,178).to(290,180).to(287.5,185.8).to(279.5,184,1.25);
    if (k==912)
        return Edge(229,167).to(236.5,168).to(241,183.5).to(233.5,182,-1.05);
    if (k==910)
        return Edge(234,168).to(240,171).to(243,185).to(236.5,183);
    auto mid=mix(crown(k).start,crown(k).end,.5);
    return Edge(mid.x,mid.y).to(mid.x,mid.y).to(mid.x,mid.y).to(mid.x,mid.y);
}

inline void collar(Brush& d,const Beat& timing,bool flat) {
    auto active=[](int k){return revolving(k)||k==867||k==910||k==912;};
    if(!active(timing.a) && (!active(timing.b)||timing.t==0.))return;
    // The throat only emerges on the lift. Keep a hidden stem behind
    // the ruff instead of shrinking a dark dot in the body.
    auto neck=[&](int key){
        if(active(key))return stem(key);
        int other=active(timing.a)?timing.a:timing.b;
        auto shape=stem(other);
        auto p=mix(shape.start,shape.end,.48);
        return Edge(p.x,p.y).to(p.x,p.y).to(p.x,p.y).to(p.x,p.y);
    };
    trace(d,neck(timing.a),neck(timing.b),timing);
    d.close();d.fillEdge(flat?0xe0e0e0:0xffe6ac,1.67,0x0b0922);
    // Short feather in front of the pale neck interrupts the upper edge.
    auto crossing=[&](int k){
        if(k==867)return Edge(285,176).to(282.8,186).to(289,177);
        if(revolving(k))return Edge(294,172).to(292,181.5).to(300,174);
        if(k==910)return Edge(234,167).to(238,177).to(241,170);
        if(k==912)return Edge(229,166).to(237,176).to(236,166);
        return neck(k);
    };
    trace(d,crossing(timing.a),crossing(timing.b),timing);
    d.close();d.fill(0x0e0b22);
}
} // namespace wood
