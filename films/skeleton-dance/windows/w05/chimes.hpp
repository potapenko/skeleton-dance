#pragma once
#include "night.hpp"

namespace midnight {
struct Chimes : Inks {
    using Inks::Inks;
    void dial(double t){
        // The painted clock leans away from the camera. The rim is much
        // thicker to the left of the spindle than on the roof side.
        Color metal=dark();
        oval(318.7,90.55,11.3,16.85,4.7);
        fillEdge(tone(0x4e3452,48),1.22,metal);
        Gradient enamel(321,86,22);
        enamel.at(0,0xfff6cf);enamel.at(.56,0xffe6b1);enamel.at(1,0xcf9484);
        oval(320.43,90.8,10.29,15.93,2.4);washEdge(enamel,200,1.15,tone(0x241831,29));
        // The compressed pivot pops up two units just after the hands meet.
        const double spring=range(t,55,56);
        Point axle{319.98+.44*spring,90.72-2.2*spring};
        for(auto p:{Point{320.7,77.6},{325.35,79.85},{328,83.3},{329.1,89.9},
                    {328.7,95.2},{324.9,101.35},{319.9,104.47},{315.85,101.87},
                    {312.65,97.9},{312.4,91.15},{313.56,84.21},{316.05,80.48}}){
            Point h=p-axle;
            lineTo(p-h*.069,p+h*.061,1.57,tone(0x67465b,98));
        }
        auto hand=[&](Point tip,double w,double head,double breadth){
            auto v=tip-axle;
            auto z=normal(v)*breadth;
            lineTo(axle,axle+v*(1-head*.72),w,metal);
            m(tip);l(axle+v*(1-head*.57)+z);l(axle+v*(1-head));
            l(axle+v*(1-head*.57)-z);close();fillEdge(metal,.64,metal);
        };
        hand({319.84+.44*spring,80.02},2.03,.49,1.58);
        // Let the longer arm back off before jumping forward. Its last
        // contraction is not another tick. It stretches over the rim at 55.
        Point tip=motion(t,{{0,311.82,94.84},{5,311.82,94.84},{6,310.5,93.9},
             {7,310.1,92.65},{8,310.05,91.54},{20,310.05,91.54},{21,310.2,94.1},
             {22,310.2,94.1},{23,311.8,87.6},{24,312.5,83.5},{36,312.5,83.5},
             {37,311.2,88.3},{38,311.2,88.3},{39,312.4,84.1},{40,314.58,79.23},
             {47,314.58,79.23},{48,316.6,81.9},{49,316.6,81.9},{50,322.9,85.3},
             {54,322.9,85.3},{55,319.9,72.3}});
        tip.x+=.5*spring;
        hand(tip,2.14+.41*spring,.44,1.95);
        oval(axle.x,axle.y,2.07,2.08);fill(metal);
        if(!flat)round(axle-Point{.61,.79},.62,0xa5726c,.64);
    }

    struct Throw {
        Point p,q;          // handles of the flexible attachment
        Point crown,rim;    // observed endpoints of the bell axis
        double span,depth,drop;
        Point clapper;      // projected from inside the mouth
    };
    static Throw swing(int n){
        // Drawing numbers relative to the cut. The first sweep starts
        // from rest. Subsequent left throws come down over the roof.
        if(n<58)return {{330,45},{331,45},{331,46},{331,62},9.5,3,1,{331,64}};
        if(n>=72)n=72+(n-72)%64;
        switch(n/2*2){
        case 58:return {{328,48},{321,45},{319,47},{318,60},9,3.4,1,{317,61}};
        case 60:return {{322,42},{317,46},{312,50},{303,52},8.4,9.1,1,{302,50}};
        case 62:return {{319,41},{317,47},{305,42},{294,39},8.1,9.5,1,{295,36.5}};
        case 64:return {{317,43},{307,44},{305,36},{299,26},6,10,1,{303,23}};
        case 66:return {{318,49},{301,50},{299,43},{295,32},8.8,5.2,1,{297,31}};
        case 68:return {{321,52},{308,55},{300,52},{290,44},10.6,5.8,1,{294,41.5}};
        case 70:return {{319,55},{311,61},{302,60},{290.9,58.8},9.4,8.4,1,{291.7,57.4}};
        case 82:return {{321,55},{322,60},{315,62},{304,66},9.3,6.7,1,{306,69}};
        case 84:return {{330,53},{327,58},{324,59},{314,61},8.3,6.4,1,{315,64}};
        case 86:return {{348,43},{345,52},{338.9,57},{327.1,58},7.5,5.2,1,{328,61}};
        case 88:return {{353,43},{360,52},{352,56},{340,58},7.2,5.8,1,{340,60}};
        case 90:return {{344,50},{361,43},{362,55},{355,61},6,4.3,1,{353,63}};
        case 92:return {{352,52},{369,35},{373,49},{370,60},6.95,3,1,{372,62}};
        case 94:return {{347,70},{360,30},{371,38},{378,49},8.3,1,0,{378,49}};
        case 96:return {{356,59},{350,33},{367,32},{378,36.9},7.86,.5,0,{380,38}};
        case 98:return {{359,69},{357,43},{365.1,41.4},{378,37.7},7.12,.5,0,{378,38}};
        case 100:return {{350,60},{358,57},{365.5,52},{375.6,46},7.07,.4,0,{375.6,46}};
        case 102:return {{345,48},{351,60},{362,61.1},{375,63.5},7.43,.3,0,{375,63.5}};
        case 114:return {{337,53},{343,59},{353,62},{367,68},8.3,.43,0,{367,68}};
        case 116:return {{311,62},{337,58},{342,60},{354,62},7.7,.65,0,{354,62}};
        case 118:return {{302,58},{321,61},{325,58},{344,58.6},7.54,.45,0,{344,58}};
        case 120:return {{305,43},{294,47},{313,56},{329,60},8,.74,0,{329,60}};
        case 122:return {{313,27},{293,36},{304,54},{320,61},8.5,1.12,0,{320,61}};
        case 124:return {{303,21},{299,40},{295,47},{301,61},9.3,1.4,0,{301,61}};
        case 126:return {{317,21},{303,30},{297,35},{293,50},8.3,1.75,1,{294,51}};
        case 128:return {{321,19},{306,22},{300,26},{293,39},8.7,1.9,1,{294,40}};
        case 130:return {{317,38},{302,38},{298,39},{288.5,39.4},8.2,6.53,1,{288,37.7}};
        case 132:return {{320,52},{310,50},{295,47},{283.3,42},9.6,4.76,1,{285,39}};
        case 134:return {{321,51},{311,60},{298,57},{286,57.3},9.16,6.61,1,{285.2,58}};
        default:
            if(n<82)return {{321,51.5},{310,58},{304.5,64},{293.2,70.1},9.65,7.65,1,{295.3,74.3}};
            return {{340,42},{349,60},{362.2,69.3},{369.4,77.8},7.05,.45,0,{372,82}};
        }
    }
    void bellAt(double t){
        int i=int(t);
        auto a=swing(i),z=swing(i+1);
        double u=t-i;
        // The crown starts to move before the lip. Both arrive exactly on
        // the measured exposure. On twos the preceding pose stays still.
        bool release=i>=81&&((i-81)%32==0);
        double lead=release?u*u:u+.29*u*(1-u),lag=release?u*u*u:u-.23*u*(1-u);
        Point root=mix(a.crown,z.crown,lead),rim=mix(a.rim,z.rim,lag);
        Point shaft=rim-root;
        auto face=normal(shaft);
        double span=lerp(a.span,z.span,lag),depth=lerp(a.depth,z.depth,lag);
        double show=lerp(a.drop,z.drop,u);
        Color outline=dark();
        arc({331,43},mix(a.p,z.p,lead),mix(a.q,z.q,lead),root,3.22,outline);
        // Both sides of the bell run to the actual ends of the lip.
        Point w=face*span;
        Gradient brass(root.x,root.y,rim.x,rim.y);
        brass.at(0,0xba7d68);brass.at(.18,0xe7b786);brass.at(.72,0xffedb6);brass.at(1,0xe3aa76);
        double folded=1.-show;
        Point bulge=shaft*(.3+.38*folded);
        m(rim-w);
        b(root+shaft*.55-w*(.81+.29*folded),root+shaft*.04-w*(.73+.05*folded),root-w*.24);
        b(root-w*.1-shaft*.28,root+w*.22-shaft*.25,root+w*.29);
        b(root+w*.74+shaft*.02,root+w*(.73+.32*folded)+shaft*.56,rim+w);
        b(rim+w*.89+bulge,rim-w*.79+bulge,rim-w);
        washEdge(brass,190,1.54,outline);
        if(show>.05){
            Gradient mouth(rim.x-4,rim.y-5,rim.x+3,rim.y+6);
            mouth.at(0,0x2b1d3b);mouth.at(.5,0x583650);mouth.at(1,0x8b5863);
            oval(rim.x,rim.y,span,depth,std::atan2(face.y,face.x)/rad);
            washEdge(mouth,61,1.29,outline);
            auto cl=mix(a.clapper,z.clapper,lag);
            lineTo(rim-shaft*.08,cl,1.7,outline,show);
            round(cl,std::max(1.5,std::min(3.55,depth*.43)),outline,show);
        }
        if(t<57.5 || (t>=116 && t<119.5) || (t>=180 && t<183.5) || (t>=244 && t<247.5)){
            // The central timber eclipses the hanging bell at rest.
            poly({{330.7,44},{335.57,46},{335.7,65},{330.8,68}});
            fill(tone(0x1c132d,25));
        }
    }
};
} // namespace midnight
