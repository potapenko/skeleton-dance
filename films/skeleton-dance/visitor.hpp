#pragma once
#include "clock.hpp"

namespace cats {
struct VisitorPose {
    static constexpr double centre=235.2;
    double f,top,fold,scaleY,extension;
    Point wrist,elbow,shoulder,hip,knee,heel;
    double toes;
    explicit VisitorPose(double t):f(t) {
        // Heights of the leading edge of the photographed skull. The body
        // vaults past the hands and compresses once when the feet land.
        // The rising drawings are exposed in pairs. Centre this long
        // movement between the two exposures and release before takeoff.
        double cadence=.41-.28*std::cos(pi*(f-2209));
        double riseTime=f-cadence*window(f,2209,2212,2236,2239);
        top=track(riseTime,{{2209,213},{2211,186},{2213,176},{2215,166},
                  {2217,154},{2219,145},{2221,133},{2223,123},{2225,112},
                  {2227,102},{2229,92},{2231,84},{2233,74},{2235,64},
                  {2237,56},{2239,48},{2245,48},{2246,36},{2247,23},
                  {2248,11},{2249,2.4},{2250,10.6},{2251,27.5},
                  {2252,48},{2253,67.5},{2254,69},{2255,66},{2256,66.7}});
        // The raised rib cage lags behind the skull during the push-off.
        // Keep the maximum spread of both feet on the photographed beat.
        extension=track(f,{{2245,0},{2247,.42},{2249,1},{2250,.71},{2252,0}});
        fold=range(f,2250.5,2254);
        scaleY=1.+.026*extension;
        wrist=motion(f,{{2203,215,194},{2207,216,194},{2222,216,194},
                      {2245,217,194},{2249,218,194},{2254,220,194}});
        elbow=motion(f,{{2203,213,194},{2205,211,174},{2207,210,173},
              {2211,204,169},{2215,199,165},{2217,188,161},{2219,181,169},
              {2221,172,175},{2223,167,178},{2225,168,178},{2227,171,171},
              {2229,173,170},{2231,177,167},{2233,180,163},{2235,182,158},
              {2237,186,153},{2239,188,148},{2241,190,142},{2245,190,142},
              {2246,195,138},{2247,202,133},{2249,211,118},{2250,210,127},
              {2251,208,137},{2252,214,146},{2253,220,147},{2255,219,146}});
        double span=track(f,{{2213,19},{2219,23},{2225,29},{2235,33},{2243,35},
                             {2245,35},{2247,29},{2249,24},{2251,31},{2253,32}});
        shoulder={centre-span,top+40-21*fold+16*extension};
        hip={218,top+136-18*fold+5.5*extension};
        knee=motion(f,{{2239,205,216},{2245,188,214},{2246,179,196},
                     {2247,173,164},{2248,179,122},{2249,189,91.3},
                     {2250,184,102},{2251,182,114},{2252,182,123},
                     {2253,188,141},{2255,188,139}});
        heel=motion(f,{{2245,209,230},{2246,205,212},{2247,205,193},
                    {2248,189,182},{2249,191,141},{2250,194,146},{2251,190,169},
                    {2252,202,194},{2253,207,196},{2255,206,196}});
        toes=track(f,{{2245,0},{2247,20},{2248,35},{2249,42},{2250,53},
                      {2251,35},{2252,14},{2253,-7},{2254,-4}});
    }
};
struct Visitor: Brush, VisitorPose {
    const Style& style;
    const Color ivory=0xffedc1;
    const Color shade=0xb3afac;
    explicit Visitor(cairo_t* c,const Style& s,double t):Brush(c),VisitorPose(t),style(s){}
    void enamel(double x,double y,double radius,double inkWidth=1.3) {
        if(style.flat){fillEdge(ivory,inkWidth,pen);return;}
        Gradient g(x+(style.lightX>x?.29:-.29)*radius,y-.24*radius,radius*1.46);
        g.at(0,0xfffbe3);g.at(.45,0xffedbf);g.at(.72,0xe1c8a9);g.at(1,0x9aa0af);
        fillEdge(g,inkWidth,pen);
    }
    void knob(Point at,double r) {
        oval(at.x,at.y,r,r*.90,-17);enamel(at.x,at.y,r,1.1);
    }
    // One curved bone with flared ends. Its rolling highlight is tied
    // to the joint axis. Small phalanges use the same outline convention.
    void bone(Point a,Point b,double width=5,double bend=0) {
        Point d=b-a,n=normal(d);
        if(std::hypot(d.x,d.y)<1.){knob(a,.57*width);return;}
        auto u=mix(a,b,.32)+n*bend,v=mix(a,b,.68)+n*bend;
        band(a,u,v,b,.61*width,.32*width,.34*width,.58*width,15);
        if(style.flat)fillEdge(ivory,width>3?1.1:.88,pen);
        else {
            double factor=(n.x*(style.lightX-a.x)+n.y*(style.lightY-a.y))<0?-1.:1.;
            Point dir=n*(width*.55*factor);
            Gradient light(a.x-dir.x,a.y-dir.y,a.x+dir.x,a.y+dir.y);
            light.at(0,0x9da8b6);light.at(.34,0xdec4a6);light.at(.77,0xffedc2);light.at(1,0xfff9dc);
            fillEdge(light,width>3?1.18:.91,pen);
        }
    }
    void knuckle(Point at,double r,double tilt) {
        Layer hold(c);shift(at.x,at.y);rotate(tilt);scale(r,r);
        move(-.4,.68);curve(-1.4,.9,-1.42,-.76,-.23,-.57);
        curve(-.12,-1.46,1.15,-1.12,1.05,-.18);
        curve(1.14,.33,.77,.85,.4,.78);curve(.15,1.05,-.15,1.03,-.4,.68);
        enamel(0,0,1.,1.18/r);
    }
    void spine() {
        // Spine visible between the floating ribs and the pelvis.
        double a=top+84,b=hip.y+4;
        for(int i=0;i<4;++i){
            double v=lerp(a,b,i/4.),h=(b-a)/4.;
            Layer hold(c);shift(centre,v);rotate(i%2?4:-6);
            move(-5,-2);curve(-4,-5,5,-4,5,-1);
            line(4,.41*h);curve(12,.49*h,9,.73*h,4,.76*h);
            line(6,h);line(-6,h);line(-5,.79*h);
            curve(-11,.84*h,-10,h*.35,-4,h*.39);close();
            enamel(0,h*.44,8.,1.1);
        }
        Layer hold(c);shift(centre,b-5);
        move(-24,-9);curve(-31,-23,-19,-27,-12,-15);
        curve(-6,-11,6,-12,12,-15);curve(22,-29,31,-21,24,-7);
        curve(21,0,22,11,16,12);curve(10,16,8,4,0,4);
        curve(-7,4,-9,15,-16,12);curve(-24,11,-19,0,-24,-9);
        enamel(0,-9,23,1.35);
        if(!style.flat)for(double sign:{1.,-1.}){
            Layer local(c);scale(sign,1.);
            move(9,-7);curve(16,-6,18,-13,21,-14);
            curve(19,-6,15,-4,12,-5);fill(0xc3a38e,.5);
            oval(14,4,2.9,4.1,17);fill(0xb59182,.23);
            move(20,-18);curve(23,-20,25,-18,25,-14);stroke(.9,0xfff9e1,.84);
        }
    }
    void chest() {
        Layer local(c);
        // The neck connects the jaw to the delayed rib cage at the apex.
        if(extension>.1)bone({centre,top+45},{centre,top+53+10*extension},10);
        shift(centre,top+43+14*extension);
        scale(1.-.16*fold-.15*extension,1.-.13*fold);
        // The lower tips of the ribs turn into the chest cavity.
        for(double sign:{1.,-1.}){
            Layer flip(c);scale(sign,1.);
            move(3,40);curve(14,43,26,53,13,55);
            curve(20,49,8,47,2,46);close();
            fillEdge(style.flat?ivory:0xbba99b,1.02,pen);
        }
        for(int i=4;i>=0;--i) {
            for(double sign:{1.,-1.}) {
                Layer flip(c);scale(sign,1.);
                const double w=std::array<double,5>{23,27,28.2,27.7,24}[i];
                double y=8.8*i;
                move(2,y+7.8);curve(w*.71,y+7,w+1,y+5,w-2,y-1.7);
                curve(w+.9,y-2,w+5,y+6,w-1,y+8.3);
                curve(w*.68,y+11.5,10,y+10,4,y+12.3);close();
                enamel(w*.44,y+4,15,1.1);
            }
        }
        for(double sign:{1.,-1.}){
            Layer flip(c);scale(sign,1.);
            move(0,0);curve(12,1,21,-1,28.,-6);
            curve(36,-15,39,-1,29,-.7);
            curve(20,1,18,5,1,6);close();enamel(16,0,16,1.18);
        }
        move(-8,-1);curve(-2,9,-7,27,-7,36);
        curve(-17,43,-26,49,-20,54);
        curve(-16,56,-15,43,0,43);
        curve(15,43,16,55,20,54);
        curve(26,49,16,41,8,36);
        curve(7,22,3,6,8,-1);close();
        if(style.flat)fill(ivory);
        else{
            Gradient g(-6,5,9,47);g.at(0,0xe7c9a2);g.at(.34,0xffefca);
            g.at(1,0xeed2ae);fill(g);
        }
        move(-19,52);curve(-8,39,8,39,19,52);stroke(1.12,pen);
        move(-7,36);curve(-15,42,-22,47,-20,52);
        move(7,36);curve(15,42,22,47,20,52);stroke(.92,pen);
        if(!style.flat){
            move(-4,17);curve(-6,28,-7,33,-5,36);stroke(1.1,0xcbac90,.53);
            move(4,16);curve(4,26,5,28,5,33);stroke(1.,0xfff7de,.81);
        }
    }
    void skull() {
        Layer keep(c);shift(centre,top);scale(1,scaleY);
        double jaw=track(f,{{2211,0},{2225,0},{2247,.6},{2249,1.6},{2252,1.2},
                             {2254,2.6},{2256,0}});
        // One opaque material in head coordinates. The mandible moves through
        // the same light as the cranium and teeth, with no restarted gradient.
        Gradient face(0.,0.,1.);
        cairo_matrix_t ellipse;
        cairo_matrix_init_scale(&ellipse,1./38.,1./66.);
        cairo_matrix_translate(&ellipse,style.lightX>centre?-9.:9.,-6.);
        cairo_pattern_set_matrix(face.p,&ellipse);
        face.at(0,0xfffdec);face.at(.36,0xfff0c9);face.at(.62,0xf6e5c5);
        face.at(.81,0xe8dac3);face.at(1,0xb7bbca);
        auto ivoryFace=[&](double outline=0.) {
            if(style.flat)color(ivory);
            else cairo_set_source(c,face.p);
            if(outline>0.){cairo_fill_preserve(c);stroke(outline,pen);}
            else cairo_fill(c);
        };
        move(-14,39);curve(-13,46+jaw,-12,55+jaw,-4,55+jaw);
        curve(11,57+jaw,14,51+jaw,14,38);close();
        ivoryFace(1.24);
        move(-13,43);curve(-10,42,9,42,14,43);
        line(13,47+jaw);curve(3,47+jaw,-9,48+jaw,-13,46+jaw);
        close();fill(pen);
        move(-23,19);curve(-23,6,-14,0,0,0);
        curve(16,-.5,24,6,23,18);
        curve(22,26,20,27,20,32);
        curve(20,37,16,36,14,38);
        line(13,43);curve(6,46,-7,46,-13,44);line(-14,39);
        curve(-17,36,-20,38,-21,32);
        curve(-21,28,-23,24,-23,19);close();
        ivoryFace(1.51);
        if(!style.flat) {
            move(-19,11);curve(-12,.5,10,-3,18,8);
            curve(9,4,-6,4,-19,11);fill(0xfffff4,.57);
            halo({12,7},11,4,0xffffff,.44);
        }
        for(double side:{-1.,1.}){
            Layer mirror(c);scale(side,1);
            move(1.3,26);curve(2.1,23.6,15.5,20.5,16.3,25.6);
            curve(18.5,31,12.4,36.9,9.5,36.2);
            curve(6.,36.7,1.2,29.8,1.3,26.);close();fill(pen);
            if(!style.flat){
                move(2,25);curve(3,23,13,21.4,16,24.3);stroke(.87,0xcea683,.69);
                move(16,31.5);curve(15,34,12,36.5,10,36.5);stroke(.97,0xfffbdb,.79);
            }
            move(-.36,31.7);curve(1,32,7,40,5,41);curve(3.5,42.8,1,39,-.36,40.5);close();fill(pen);
        }
        for(int k=-2;k<=2;++k){
            double x=k*5.1,low=44.1-.066*x*x*.15;
            move(x-2.15,low-2.1);line(x-2.07,low+.46);
            curve(x-1.,low+1.1,x+.91,low+1.2,x+2.1,low+.46);
            line(x+2.15,low-2.1);ivoryFace();
            lineTo({x+2.36,low-2.3},{x+2.36,low+.71},.82,pen);
            oval(x,low+3.26+jaw,2.22,2.11);ivoryFace();
            lineTo({x+2.2,low+1.3+jaw},{x+2.2,low+4.7+jaw},.85,pen);
        }
    }
    // Draw left limbs in set space. Mirror only the local part, not the set.
    void toesOnStone(Point support){
        double plant=range(f,2251.6,2253.3);
        Layer keep(c);shift(support.x,support.y);rotate(toes);
        for(int i=0;i<4;++i){
            Point root{1.,-6.+i*2.25};
            Point joint{-19.+i*1.8,root.y-2.6};
            Point tip{joint.x-13+1.1*i-4.4*extension,
                      joint.y+plant*(12+2*i)+(1.-plant)*(i-1.5)*(4.+1.8*extension)};
            bone(root,joint,2.55,.98);
            band(joint,joint+Point{-5.,-1.},mix(joint,tip,.7)+Point{-1.,-2.},tip,1.56,1.36,1.18,.21);
            fillEdge(ivory,.96,pen);
        }
        if(extension>.04) {
            oval(-4,-3,7.6*extension,5.1*extension);enamel(-4,-3,7.7,1.12);
        }
        knuckle({1,-3},6.7,21);
    }
    void footAndLeg(bool returning){
        // The second knee follows at a different height on the original vault.
        double lag=returning?extension:0.;
        Point joint=knee+Point{-8.5*lag,11.7*lag};
        Point support=heel+Point{3.-4.*lag,4.1+4.4*lag}*extension;
        bone(hip,joint,7.,1.9);knob(hip,4.3);
        bone(joint,support,6.3,1.45);knuckle(joint,7.1,34);
        toesOnStone(support);
    }
    void arm(){
        if(f>=2215.) {
            double w=range(f,2215,2219);
            Point rising=mix({elbow.x+12,207},shoulder,w);
            if(fold>.03)bone(rising,mix(shoulder,{centre-20,top+43},fold),4.1,-1.5);
            bone(rising,elbow,5.5,2.);
            knuckle(rising,5.4,-25);
        }
        bone(elbow,wrist,4.9,2.3);
        if(f>=2204){
            knuckle(elbow,5.8,41);
            knob(mix(wrist,elbow,.087),3.9);
        }
    }
    // The hands have three long fingers and one opposing thumb. Every
    // action before the grip lasts two source exposures. The hands fan,
    // bend at the distal joints, reach the slab and only then hang over it.
    // Never infer the hand clock from the later timing of the shoulders.
    double graspTime() const {
        if(f<=2189.)return f;
        if(f>=2205.)return f;
        const double q=(f-2189.)*.5;
        const double u=q-std::floor(q);
        return 2189.+2.*(std::floor(q)+track(u,{{0,0},{.42,.026},{.5,.043},{1,1}}));
    }
    Point palm() const {
        return motion(graspTime(),{{2188,214,243},{2189,214,217.8},{2191,214,197.8},
             {2193,215,184.7},{2195,215,173.7},{2197,214,156.3},{2199,215,165.8},
             {2201,215,184.3},{2203,216,184.1},{2205,216,192.},{2222,216,192.},
             {2245,217,192.},{2249,218,192.},{2254,220,192.}});
    }
    void hand() {
        const double t=graspTime();
        Point root=palm();
        // Four bend landmarks per pose. Each tip can lag its own knuckle.
        using Row=std::array<Point,4>;
        struct Spread{Row middle,distal,end;};
        static constexpr Spread poses[]={
          {{{{208,206},{213,207},{218,206},{222,218}}},
           {{{206,198},{212,197},{219,197},{224,213}}},
           {{{206,189},{212,188},{220,189},{224,209}}}},
          {{{{208,185},{213,184},{219,184},{225,193}}},
           {{{205,176},{213,174},{221,174},{228,185}}},
           {{{204,165},{213,163},{222,164},{229,179}}}},
          {{{{207,171},{213,170},{220,170},{226,178}}},
           {{{203,159},{213,156},{223,157},{228,167}}},
           {{{201,150},{213,146},{226,147},{230,159}}}},
          {{{{209,161},{214,160},{221,160},{227,168}}},
           {{{205,148},{214,147},{223,148},{230,163}}},
           {{{199,139},{214,138},{229,139},{232,157}}}},
          {{{{204,141},{213,142},{221,140},{226,155}}},
           {{{198,129},{213,124},{224,129},{232,150}}},
           {{{193,145},{217,132},{227,141},{231,141}}}},
          {{{{207,153},{215,151},{223,152},{226,165}}},
           {{{201,143},{216,139},{227,139},{231,162}}},
           {{{193,158},{217,155},{231,154},{235,164}}}},
          {{{{208,171},{215,170},{224,172},{224,182}}},
           {{{203,162},{214,158},{227,158},{230,175}}},
           {{{202,184},{214,181},{229,178},{234,184}}}},
          {{{{201,193},{209,193},{222,194},{228,188}}},
           {{{202,205},{211,207},{225,207},{233,194}}},
           {{{208,221},{217,225},{223,224},{234,204}}}},
          {{{{204,199},{212,199},{220,199},{228,199}}},
           {{{205,212},{212,215},{219,216},{226,212}}},
           {{{207,225},{211,230},{217,231},{224,224}}}}
        };
        double pos=std::clamp((t-2189.)*.5,0.,8.);
        int i=std::min(7,int(pos)),j=i+1;
        double u=pos-i;
        Point slide=t<2189?Point{0.,(2189-t)*26.}:Point{root.x-216.,0.}*range(t,2203.,2205.);
        auto joint=[&](Row Spread::*field,int n){
            return mix((poses[i].*field)[n],(poses[j].*field)[n],u)+slide;
        };
        const double down=range(t,2201,2203);
        auto meat=[&](){
            Layer hold(c);shift(root.x,root.y);
            move(-8,2);curve(-10,-3,-7,-5,-3.6,-5.4);
            curve(-1.4,-7.,3.9,-6.3,5.8,-4.);
            curve(11.,-3.,10.,2.7,6.2,4.);
            curve(4.2,6.,-5,5.6,-8,2.);close();
            enamel(0,-.6,9.3,1.21);
            if(!style.flat) {
                move(-5,2);curve(-2.,-1.6,.35,-1.9,4.3,-.3);stroke(.83,0x92786a,.72);
                move(-4,-2);curve(-1,-3,2,-3.2,3.7,-2.5);stroke(.72,0xfff9dd,.97);
            }
        };
        if(down>.52)meat();
        for(int n=0;n<4;++n){
            Point start=root+Point{(n-1.25)*4.26,lerp(-1.7,2.3,down)};
            Point a=joint(&Spread::middle,n);
            Point b=joint(&Spread::distal,n);
            Point tip=joint(&Spread::end,n);
            bone(start,a,3.42,1.1*(n-1.3));bone(a,b,3.28,n==3?-.87:.19);
            const double bend=down*std::array<double,4>{1.46,.05,-.83,-1.22}[n];
            band(b,mix(b,tip,.32)+Point{bend*.3,0},mix(b,tip,.72)+Point{bend,0},
                 tip,1.71,1.31,1.16,1.2-.95*down);fillEdge(ivory,.94,pen);
            if(down<.87)knob(tip,1.61*(1.-range(down,0.,.9)));
            knob(a,1.79);knob(b,1.68);
        }
        if(down<=.52)meat();
    }
    template<class F> void pair(F fn){
        for(int n=0;n<2;++n) {
            Layer mirror(c);
            if(n){shift(centre*2.,0);scale(-1,1);}
            fn(n==1);
        }
    }
    void perform() {
        if(f<=2188.)return;
        if(!style.flat)halo({235,202.5},43,3.5,0x4d2846,.78*range(f,2202,2206));
        {
            Layer behind(c);
            // The raised body is behind the centre marker. The splayed
            // ankle bones clear its top as the visitor swings his legs over.
            move(138,-8);line(332,-8);line(332,206);line(280,204);
            line(275,199);line(197,197.5);line(188,204);line(138,207);close();clip();
            if(f>=2244.5 && f<2251.5)pair([&](bool side){footAndLeg(side);});
            if(f>=2229.)spine();
            if(f>=2217.)chest();
            if(f>=2210.)skull();
            if(f>=2204.3) pair([&](bool){arm();});
            if(f<2204.3)pair([&](bool){
                const Point root=palm();
                Point low=mix({217,223},elbow,range(f,2203.53,2204.87));
                bone(low,root,5.,-1.33);
                if(f<2202.)knob(root+Point{0,5},3.98);
            });
            if(graspTime()<2201.73)pair([&](bool){hand();});
        }
        if(f>=2251.5)pair([&](bool side){footAndLeg(side);});
        if(graspTime()>=2201.73)pair([&](bool){hand();});
    }
};
} // namespace cats
