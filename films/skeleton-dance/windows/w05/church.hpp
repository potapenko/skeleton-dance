#pragma once
#include "night.hpp"

namespace midnight {
struct Church : Inks {
    using Inks::Inks;

    // Both aisles, the apex and the small holes between the cusps stay
    // independent. The two nearest windows have different aspect ratios.
    void arch(double x,double top,double width,double height,bool east,bool far){
        Layer save(c);
        shift(x,top);scale(width/24,height/62);
        const Color bevel=tone(far?(east?0x403a59:0x34304e):east?0x967e9c:0xb3a3b3,far?72:145);
        const Color deep=tone(far?0x272443:east?0x292140:0x1a1636,far?42:east?42:30);
        move(-12,60);line(-12,24);
        curve(-12,13,-8,6,.2,.1);curve(8,6,12,13,12,24);
        line(12,62);close();fillEdge(bevel,.9,tone(far?0x3a335a:0x5c5175,70));
        move(-12,60);line(-12,24);curve(-12,13,-8,6,.2,.1);
        curve(4,2,7.8,7.5,8.7,10);curve(1.2,4.5,-7.6,12,-8.5,23.5);
        line(-8.8,60);close();fill(tone(far?0x2e284b:0x514567,61));
        move(-4.5,9);curve(-4.1,6,-.3,1.6,.3,2);line(4.8,7.2);
        curve(2.1,5.6,-1,6.3,-4.5,9);fill(deep);
        oval(1.2,11.5,3.45,east?4.9:3.46,east?-4:26);fill(deep);
        poly({{-6.9,15.6},{-5.6,11.8},{-3.6,15.1}});fill(deep);
        poly({{5.9,14.8},{6.4,10.7},{8.7,14.8}});fill(deep);
        Gradient recess(.1,14,1,61);
        recess.at(0,deep);recess.at(.7,blend(deep,0x14102f,.4));recess.at(1,blend(deep,0x655180,.29));
        for(int i=0;i<2;++i){
            const double l=i?1.95:-8.62, r=i?10.73:.05, mid=i?6.46:-4.02;
            double sy=i?1.45:.52;
            move(l,59.7+sy);line(l,23.2);line(l+.76,22);
            curve(l-.8,19.4,mid-1.9,16.3,mid,16.3);
            curve(r,16.3,r+.5,19.9,r-1.1,22.1);
            line(r,23.6);line(r,60.3+sy);close();
            wash(recess,far?43:east?44:28);
            if(!flat){
                arc({l+.41,59},{l+1,47},{l-.08,28},{l+.7,23.8},.93,0x757199,.25);
                arc({mid-3,17},{mid-1,15},{mid+2,15},{mid+3,17},.61,0xffdbaf,far?.1:.51);
            }
        }
        if(!flat){
            arc({1.2,23.4},{1,30},{1,52},{1.2,60},.55,0xffdfc3,far?(east?.072:.018):.52);
            arc({11.9,54},{11.8,28},{16,14},{1,-.5},1.13,0xffe5c0,far?.15:.55);
        }
    }

    void stonework(double x,double y,double w,double h,double height,Color shade,Color light){
        if(flat)return;
        Random rng{849483};
        for(double v=y;v<y+h;v+=height){
            double a=x-rng.between(0,17);
            while(a<x+w){
                double b=a+rng.between(17,41);
                poly({{a,v},{b,v+.52},{b-.1,v+height},{a-.6,v+height-.37}});
                fill(rng.next()<.44?light:shade,rng.between(.016,.075));
                a=b;
            }
            lineTo({x,v},{x+w,v+1},.47,shade,.1);
        }
    }
    void nave(){
        Gradient side(389,170,393,263);
        side.at(0,0x211938);side.at(.28,0x51466e);side.at(.63,0x48446e);side.at(1,0x272b50);
        poly({{372,172},{494,177},{494,262},{369,258}});
        washEdge(side,62,1.4,dark());
        {
            Layer save(c);
            poly({{372,177},{492,180},{492,262},{374,260}});clip();
            stonework(377,180,119,92,11,0x150f32,0xc6a9b1);
            haze({403,237},68,38,0x8297b6,.24);
            arch(408.2,185.8,16.65,52.8,false,true);
            if(!flat){
                // Light on the recessed central bar fades towards the sill.
                Gradient returnLight(408,198,408,236);
                returnLight.at(0,0x948698,.4);returnLight.at(.19,0x8c7c91,.27);
                returnLight.at(.42,0x9281a1,.04);returnLight.at(.98,0x443959,.08);
                move(408.9,199.2);line(408.9,236);lineWash(returnLight,1.31);
                haze({407.9,197.2},13,8,0xb39db4,.3);
                haze({407.9,236.6},15,4.5,0x2b2247,.72);
            }
            arch(447.6,187.7,16.9,50,true,true);
        }
        Gradient roof(413,90,398,185);
        roof.at(0,0x281b42);roof.at(.47,0x40315b);roof.at(.78,0x3b3055);roof.at(1,0x211b38);
        move(332,78);curve(371,91,416,112,456,105.6);line(493,155);
        line(492,184.5);line(374,179.4);close();washEdge(roof,49,1.2,tone(0x211734,31));
        {
            Layer keep(c);
            move(332,78);curve(371,91,416,112,456,105.6);
            line(493,155);line(492,184.5);line(374,179.4);close();clip();
            if(!flat){
                haze({418,153},83,62,0x977092,.24);
                Random rng{45769};
                for(int i=0;i<105;++i){
                    auto u=rng.between(342,493),v=rng.between(86,185);
                    halo({u,v},rng.between(3,19),rng.between(1.8,6),i%2?0x150f2b:0x9b7894,.16);
                }
                for(double y=91;y<183;y+=9.6){
                    double k=(180-y)/98;
                    arc({331,y},{371,y+1+15*k},{444,y+4+24*k},{489,y+4+21*k},.71,0x1b1336,.25);
                }
            }
        }
        arc({372,178},{401,180},{451,180},{493,182.5},1.72,tone(0x9a809b,119));
        lineTo({379,181.4},{493,185},1.8,tone(0x241c3b,36));
    }
    void facade(){
        // Left eave curls away from the lit wall. The right one lies in front
        // of the nave, narrowing the strip of sky beside the tower.
        move(310,94);curve(298,116,276,163,261.4,175.7);line(274,178.8);
        curve(294,150,307,131,318,100);close();fillEdge(tone(0x201932,26),.83,dark());
        arc({309,94},{290,130},{276,158},{262,174},1.56,tone(0xcbb3ae,151));
        Gradient face(316,71,305,251);
        face.at(0,0xa08294);face.at(.37,0xb29ab1);face.at(.64,0xd4b8b0);
        face.at(.9,0xaa99b2);face.at(1,0x8986a8);
        auto west=[&](){
            move(271.7,248);line(272.5,178);curve(286,159,304,134,308.1,112);
            line(306.5,68.5);line(333.5,64);line(335,255);close();
        };
        west();washEdge(face,167,1.15,tone(0x453a58,59));
        {
            Layer save(c);west();clip();
            stonework(270,78,70,188,12.6,0x302447,0xffebc9);
            haze({307,159},48,89,0xffdb9e,.36);
            haze({288,241},52,59,0x78c9cb,.44);
            arc({308.1,110},{310,163},{305,205},{305,256},.91,tone(0x493859,52),.72);
        }
        Gradient front(377,140,353,259);
        front.at(0,0x72587c);front.at(.44,0xb995a6);front.at(.86,0x9084a5);front.at(1,0x6f789f);
        auto east=[&](){
            move(333,82);curve(344,119,357,154,383.8,182.1);
            line(382,260.8);line(333,257);close();
        };
        east();washEdge(front,142,1.15,tone(0x453956,53));
        {
            Layer save(c);east();clip();
            stonework(328,116,63,151,12.1,0x312947,0xffd7ab);
            haze({365,229},50,59,0x9dc9c1,.33);
            poly({{333,78},{340,123},{342.4,258},{332,257}});fill(tone(0x392e50,57));
        }
        arc({331.8,80},{342.9,115},{360.2,159},{377.1,178.6},3.6,tone(0x4c3c59,57));
        arc({331.8,80},{343,115},{360.4,159},{377.1,178.6},1.56,tone(0xfbd4ac,190));
        arch(291.7,171.3,22.7,62.7,false,false);
        arch(360.15,171,25.4,69.1,true,false);
    }
    void tower(){
        Color post=tone(0x1c132d,25);
        // The clear trapezoids look directly on the moon. The three posts
        // join the angled sill and the underside of the roof.
        poly({{306.6,69},{333.2,63.9},{351.8,67.2},{351.4,86.9},{333,82.5},
              {332,67.2},{306.4,73.7}});fill(post);
        poly({{307,45.9},{310.7,47.1},{311.2,69.7},{306.7,70.3},{305.3,47}});fill(post);
        poly({{329,46.1},{334.9,46},{334.8,66},{329.2,68.7}});fill(post);
        poly({{348.8,47},{353.8,47.6},{352.8,86.8},{348.25,84.7}});fill(post);
        lineTo({309.6,48},{310.9,69.2},.74,tone(0xa36773,69));
        lineTo({334.9,48.6},{334.8,65},.79,tone(0xc6967c,68));
        lineTo({307.8,70.3},{331.2,65.9},.9,tone(0xd6a691,112));
        poly({{301.7,46.8},{330,38.3},{352.8,49.8},{333,52.1},{331,51.7},
              {326,51.8},{307,49.4}});fill(dark());
        Gradient slate(304,0,331,43);
        slate.at(0,0x5a496f);slate.at(.5,0xab8c97);slate.at(1,0x462e58);
        auto cone=[&](){poly({{301.8,46.5},{320,-9},{330,-7},{331.4,39.2}});};
        cone();washEdge(slate,112,1.48,post);
        if(!flat){
            Layer in(c);cone();clip();
            Random rng{527};
            for(int j=0;j<10;++j){
                double y=j*5.36-2;
                for(double x=j%2?300:294;x<335;x+=10.5){
                    double sy=y-(x-303)*.18;
                    poly({{x,sy},{x+10,sy-1.8},{x+10.2,sy+3.4},{x-.2,sy+5}});
                    fill(rng.next()<.5?0xffddad:0x291e42,rng.between(.14,.4));
                }
            }
        }
        poly({{329,-6},{337.7,-6},{353.8,49.3},{331,39.8}});fillEdge(post,1.1,dark());
        lineTo({316.1,3},{302.6,45},.89,tone(0xffdfaa,123));
    }

    void creepers(){
        // Vines break the lit corner but leave both mullions intact.
        Color wire=tone(0x2e2343,32);
        chain({{316,251},{323,226},{333,203},{329,178},{342,157},{345,138}},2.25,wire);
        arc({310,192},{316,184},{318,204},{331,198},1.4,wire);
        arc({328,207},{345,202},{338,155},{360,163},1.2,wire);
        arc({333,178},{324,170},{335,166},{329,160},1,wire);
        arc({256,251},{256,237},{266,257},{275,217},1.5,wire);
        Random rng{4526};
        auto patch=[&](double x,double y,double w,double h,int leaves){
            for(int i=0;i<leaves;++i){
                double u=rng.between(0,2*pi),r=std::sqrt(rng.next());
                Point base={x+r*w*std::cos(u),y+r*h*std::sin(u)};
                Point tip={rng.between(-4,4),rng.between(-5.9,2)};
                auto col=tone(blend(0x131632,0x554167,rng.next()*.8),32);
                leaf(base,tip,rng.between(1.35,3.16),col);
                if(i%5==1&&!flat)lineTo(base+tip*.47,base+tip,.83,0xd8b3a7,.58);
            }
        };
        patch(324,231,6,18,38);patch(317,243,6,5,12);patch(330,207,9,18,61);
        patch(319,195,8,13,25);patch(333,180,8,16,42);patch(344,167,7.5,14,38);
        patch(348,157,5.5,17,12);patch(355,162,6,4,13);
        patch(261,244,13,9,34);patch(273,231,6.3,23,53);patch(254,234,7,8,14);
        patch(478,238,16,24,137);patch(472,253,23,12,68);patch(485,218,10,14,43);
        wire=tone(0x342941,37);
        chain({{376,261},{373,246},{367,242},{368,235}},1.97,wire);
        chain({{371,248},{378,239},{376,225},{385,222}},1.6,wire);
        chain({{378,239},{386,235}},1.25,wire);
        lineTo({377,243},{389,245},1.35,wire);
        leaf({381,225},{8,-8},3.7,wire);
        leaf({381,237},{9,-3.5},3.4,wire);
        leaf({381,243},{10,-1},3,wire);
    }
    void draw(){nave();facade();tower();creepers();}
};
} // namespace midnight
