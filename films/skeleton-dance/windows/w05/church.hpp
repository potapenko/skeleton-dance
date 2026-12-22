#pragma once
#include "night.hpp"
#include "light.hpp"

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
        line(12,62);close();
        auto border=tone(far?0x3a335a:0x5c5175,70);
        if(far&&east&&!flat){
            // The last mullion recedes into the cool sill shadow. Keep the
            // small upper tracery lit and the silhouette of the jamb intact.
            paintSurface(c,[bevel](double u,double v){
                return Pigment(bevel).toward(0x2d2746,.78*range(v,39,57)*bell(u,1,2.8));
            });
            stroke(.9,border);
        }else fillEdge(bevel,.9,border);
        move(-12,60);line(-12,24);curve(-12,13,-8,6,.2,.1);
        curve(4,2,7.8,7.5,8.7,10);curve(1.2,4.5,-7.6,12,-8.5,23.5);
        line(-8.8,60);close();fill(tone(far?0x2e284b:0x514567,61));
        move(-4.5,9);curve(-4.1,6,-.3,1.6,.3,2);line(4.8,7.2);
        curve(2.1,5.6,-1,6.3,-4.5,9);fill(deep);
        oval(1.2,11.5,3.45,east?4.9:3.46,east?-4:26);fill(deep);
        poly({{-6.9,15.6},{-5.6,11.8},{-3.6,15.1}});fill(deep);
        poly({{5.9,14.8},{6.4,10.7},{8.7,14.8}});fill(deep);
        for(int i=0;i<2;++i){
            const double l=i?1.95:-8.62, r=i?10.73:.05, mid=i?6.46:-4.02;
            double sy=i?1.45:.52;
            move(l,59.7+sy);line(l,23.2);line(l+.76,22);
            curve(l-.8,19.4,mid-1.9,16.3,mid,16.3);
            curve(r,16.3,r+.5,19.9,r-1.1,22.1);
            line(r,23.6);line(r,60.3+sy);close();
            if(flat)fill(tone(deep,far?43:east?44:28));
            else {
                paintSurface(c,[=](double s,double t){
                    double v=(t+.019*s-14.)/47.;
                    return Pigment(deep).toward(0x14102f,.4*range(v,0,.72))
                                        .toward(0x655180,.31*range(v,.66,1.08));
                });
                cairo_new_path(c);
                arc({l+.41,59},{l+1,47},{l-.08,28},{l+.7,23.8},.93,0x757199,.25);
                arc({mid-3,17},{mid-1,15},{mid+2,15},{mid+3,17},.61,0xffdbaf,far?.1:.51);
            }
        }
        if(!flat){
            if(far&&east){
                Gradient strip(1,23,1,60);
                strip.at(0,0xffdfc3,.074);strip.at(.65,0xffdfc3,.059);
                strip.at(1,0xffdfc3,0);
                move(1.2,23.4);curve(1,30,1,52,1.2,60);lineWash(strip,.55);
            }else arc({1.2,23.4},{1,30},{1,52},{1.2,60},.55,0xffdfc3,far?.018:.52);
            arc({11.9,54},{11.8,28},{16,14},{1,-.5},1.13,0xffe5c0,far?.15:.55);
        }
    }

    // Keep the courses in the masonry, but let the colour diffuse across
    // each joint. The much narrower ink on the arches is a separate layer.
    static double mortar(double x,double y,double height){
        double row=(y-.013*x+.15*std::sin(x*.117))/height;
        double d=(row-std::floor(row))*height;
        double h=std::min(d,height-d);
        double joint=std::sin(.119*x+1.76*std::floor(row)+.23*std::sin(.6*row));
        double face=std::sin(.092*x-.83*std::floor(row))+.5*std::sin(x*.17+.06*y);
        return (.85*face-1.25*bell(joint,0,.12))*range(h,0,2.7)
               -2.3*bell(h,0,.58)+.9*bell(d,.96,.91);
    }
    template<class F> void wall(F material,unsigned grey,double w,Color edge){
        if(flat)fillEdge(tone(0,grey),w,edge);
        else {
            paintSurface(c,material);
            stroke(w,edge);
        }
    }
    void nave(){
        // The foot sits behind the markers. It picks up cool ground light,
        // so the bat passing in front has its own edge all the way down.
        poly({{372,172},{494,177},{494,262},{369,258}});
        wall([](double x,double y){
            // The eaves shade the top, and the cool ground lights the sill.
            double z=y-.043*(x-389);
            auto col=Pigment(0x221a39).toward(0x52476f,range(z,170,198))
                                      .toward(0x46416b,range(z,194,232))
                                      .toward(0x282c50,range(z,221,268));
            return col.toward(0x8297b6,.25*bell(x,403,47)*bell(y,237,26))
                      .value(mortar(x-377,y-180,11));
        },62,1.4,tone(0x292444,40));
        {
            Layer save(c);
            poly({{372,177},{492,180},{492,262},{374,260}});clip();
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
        move(332,78);curve(371,91,416,112,456,105.6);line(493,155);
        line(492,184.5);line(374,179.4);close();
        wall([](double x,double y){
            double z=y-(x-413.)*.158;
            auto slate=Pigment(0x281b42).toward(0x40315b,range(z,87,141))
                                       .toward(0x362b4f,range(z,139,177))
                                       .toward(0x211b38,range(z,161,189));
            slate=slate.toward(0x977092,.235*bell(x,418,52)*bell(y,153,37));
            // Courses flatten as they approach the gutter. Resolve the
            // shadow and reflection of each lip together with the wash.
            double u=unit((x-331)/158);
            double arch=3*u*(1-u)*(1-u)*15+3*u*u*(1-u)*24+21*u*u*u;
            double q=(y-4*u-180*arch/98)/(1-arch/98);
            double d=std::remainder(q-91,9.6);
            double cloud=1.48*std::sin(.146*x+.21*q)+1.21*std::sin(.092*x-.46*q)
                         +1.05*std::sin(.263*x+.62*q)*std::cos(.074*x);
            return slate.value(cloud-3.4*bell(d,0,.68)+1.72*bell(d,1.3,1.02));
        },49,1.2,tone(0x211734,31));
        arc({372,178},{401,180},{451,180},{493,182.5},1.72,tone(0x9a809b,119));
        lineTo({379,181.4},{493,185},1.8,tone(0x241c3b,36));
    }
    void facade(){
        // Left eave curls away from the lit wall. The right one lies in front
        // of the nave, narrowing the strip of sky beside the tower.
        move(310,94);curve(298,116,276,163,261.4,175.7);line(274,178.8);
        curve(294,150,307,131,318,100);close();fillEdge(tone(0x201932,26),.83,dark());
        arc({309,94},{290,130},{276,158},{262,174},1.56,tone(0xcbb3ae,151));
        auto west=[&](){
            move(271.7,248);line(272.5,178);curve(286,159,304,134,308.1,112);
            line(306.5,68.5);line(333.5,64);line(335,255);close();
        };
        west();
        wall([](double x,double y){
            double z=y-.061*(x-316);
            auto lime=Pigment(0x987c92).toward(0xb09ab0,range(z,69,145))
                                       .toward(0xd3b7b1,range(z,128,190))
                                       .toward(0xa796b0,range(z,181,239))
                                       .toward(0x8583a7,range(z,221,257));
            return lime.toward(0xffdb9e,.34*bell(x,307,29)*bell(y,159,51))
                       .toward(0x78c9cb,.42*bell(x,288,33)*bell(y,241,37))
                       .value(mortar(x-270,y-78,12.6));
        },167,1.15,tone(0x453a58,59));
        {
            Layer save(c);west();clip();
            arc({308.1,110},{310,163},{305,205},{305,256},.91,tone(0x493859,52),.72);
        }
        auto east=[&](){
            move(333,82);curve(344,119,357,154,383.8,182.1);
            line(382,260.8);line(333,257);close();
        };
        east();
        wall([](double x,double y){
            double z=y-.202*(x-377);
            auto lime=Pigment(0x70577b).toward(0xb694a5,range(z,132,194))
                                       .toward(0x8e83a4,range(z,188,247))
                                       .toward(0x6f789f,range(z,231,265));
            return lime.toward(0x9dc9c1,.31*bell(x,365,31)*bell(y,229,35))
                       .value(mortar(x-328,y-116,12.1));
        },142,1.15,tone(0x453956,53));
        {
            Layer save(c);east();clip();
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
        auto cone=[&](){poly({{301.8,46.5},{320,-9},{330,-7},{331.4,39.2}});};
        cone();
        wall([](double x,double y){
            double u=((x-304)*27+y*43)/2578;
            return Pigment(0x5a496f).toward(0xab8c97,range(u,0,.55))
                                    .toward(0x462e58,range(u,.47,1.01));
        },112,1.48,post);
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
