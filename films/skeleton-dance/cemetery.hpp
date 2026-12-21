#pragma once
#include "wind.hpp"

namespace cats {
struct Cemetery: Brush {
    const Style& look;
    Random rng{2347};
    Cemetery(cairo_t* ctx,const Style& s):Brush(ctx),look(s){}
    Color tone(Color a, Color flat) const {return look.flat?flat:a;}
    void heavens() {
        // Unbroken sky. There are no cut-outs or cat coordinates in this field.
        if(look.flat)paint(look.sky);
        else{
            Gradient g(0,-11,0,234);
            g.at(0,0x211948);g.at(.18,0x39285f);g.at(.43,0x604583);
            g.at(.61,blend(look.sky,0x533572,.27));g.at(.79,look.sky);
            g.at(1,0x65689a);paint(g);
            halo({211,178},276,121,0xe692ac,.20);
            halo({74,80},173,212,0x282363,.26);
            halo({332,155},176,138,0x5356a6,.28);
            halo({look.lightX,look.lightY},224,204,0xf992a7,.45);
            halo({look.lightX,look.lightY},137,139,0xffba83,.39);
            halo({look.lightX,look.lightY},89,89,0xffde9a,.48);
            for(int i=0;i<28;++i)
                halo({rng.between(2,455),rng.between(51,166)},rng.between(24,127),
                     rng.between(6,33),i%2?0xdca0bc:0x382861,rng.between(.04,.092));
        }
        const double x=441,y=77;
        oval(x,y,68,68.5,-9);
        if(look.flat)fill(0xffedb7);
        else {
            Gradient m(419,65,98);
            m.at(0,0xfffce6);m.at(.52,0xfff5ca);m.at(.72,0xffe9af);m.at(1,0xffcd8a);
            fillEdge(m,.66,0xffefbd);
            Layer keep(c);
            oval(x,y,67.8,68.3,-9);clip();
            halo({421,39},55,50,0xfffcef,.58);
            halo({460,110},61,40,0xffbc82,.17);
            for(int i=0;i<14;++i){
                double a=rng.between(-1,2.9),r=rng.between(46,71);
                halo({x+std::cos(a)*r,y+std::sin(a)*r},rng.between(5.,21.),rng.between(4.,13.),
                     0xde9181,.05);
            }
        }
    }
    void shrub(Point p,double r,Color base) {
        Layer keep(c);shift(p.x,p.y);scale(r,r);
        for(int i=0;i<15;++i) {
            double x=rng.between(-1,1),h=rng.between(.26,.98)*(1-.45*x*x);
            oval(x*.89,-.24-h*.15,.17+.08*rng.next(),h*.58,x*48);fill(base);
        }
        oval(0,.12,1.08,.59);fill(base);
    }
    void cross(Point at,double h,double angle, Color col,double weight) {
        Layer keep(c);shift(at.x,at.y);rotate(angle);
        lineTo({0,0},{0,-h},weight,col);
        lineTo({-.29*h,-.72*h},{.29*h,-.72*h},weight,col);
        if(weight>2.8)lineTo({weight*.38,-h},{weight*.38,-.35*h},.6,0xf0c5bd,.22);
    }
    void headstone(double x,double y,double w,double h,double turn,Color base) {
        Layer keep(c);shift(x,y);rotate(turn);
        poly({{-w*.45,0},{-w*.5,-h},{w*.34,-h},{w*.42,0}});fill(base);
        poly({{w*.34,-h},{w*.5,-h+1.8},{w*.55,0},{w*.42,0}});
        fill(blend(base,pen,.35));
        if(!look.flat) {
            lineTo({-w*.5,-h},{w*.34,-h},1.1,0xefe9cd,.45);
            halo({0,0},w*1.4,6,0x10172f,.69);
        }
    }
    void farGround() {
        // Separate seeds keep the same hedge and grass positions in the
        // flat and lit passes even when the atmospheric detail is disabled.
        rng.state=2418788377u;
        // The bobbing characters reveal the same hedges at every height.
        Gradient g(0,155,0,255);g.at(0,0x534378,0);g.at(.72,0x424173,.74);g.at(1,0x343967);
        move(-3,245);line(-3,180);curve(120,165,233,212,330,180);
        curve(403,151,424,174,490,149);line(490,250);close();
        if(look.flat)fill(0x5e4f80);else fill(g);
        for(int j=0;j<57;++j) {
            double x=rng.between(0,497), h=202+6*std::sin(x*.058)-17*range(x,335,436);
            if(x>166&&x<306)h+=9;
            shrub({x,h},rng.between(9,19),blend(0x524977,0x393564,rng.next()*.74));
        }
        shrub({42,181},35,0x302d58);shrub({459,184},55,0x39305c);
        shrub({398,191},29,0x403862);shrub({176,212},17,0x4d4974);
        // Bare stems behind the left marker.
        for(double x:{59.,66.,71.,77.}){
            double top=x==59?83:x==77?103:133;
            band({x+7,205},{x+2,168},{x+4,118},{x,top},2.4,.95,.77,0);fill(0x382951,.73);
            move(x+2,top+22);curve(x+8,top+19,x+6,top+9,x+7,top+6);stroke(.91,0x473461,.85);
        }
        cross({105,202},27,-9,0x3c3966,4);
        cross({299,227},31,10,0x393965,4);
        for(int j=0;j<16;++j) {
            double x=rng.between(0,488),y=rng.between(225,239);
            headstone(x,y,rng.between(4,13),rng.between(16,31),rng.between(-14,14),0x3d4168);
        }
        Gradient grass(0,206,0,359);
        grass.at(0,0x617493);grass.at(.18,0x457492);grass.at(.43,0x23446a);
        grass.at(.75,0x101c3c);grass.at(1,0x0a0c26);
        move(0,214);curve(88,198,170,233,252,219);
        curve(340,202,410,203,488,212);line(488,360);line(0,360);close();
        if(look.flat)fill(0x416889);else fill(grass);
        if(!look.flat){
            halo({98,230},127,50,0x92e1cf,.43);
            halo({413,243},81,63,0x7fd8cc,.33);
            halo({224,242},130,93,0x151734,.63);
        }
        headstone(61,228,21,53,4,0x414470);
        headstone(184,239,14,27,-9,0x323356);
        headstone(291,234,12,23,8,0x3f4267);
        headstone(427,248,21,52,-9,0x25284a);
        headstone(439,258,22,17,-5,0x394669);
        headstone(474,282,26,59,14,0x191c3b);
        cross({410,229},61,-32,0x302b50,6);
        for(double x:{390.,427.,469.})
            lineTo({x,218},{x+2,182+x*.009},5.3,0x2c2548);
        lineTo({377,177},{483,202},4.1,0x292345);
        lineTo({377,175},{483,200},.7,0xa390af,.65);
        if(!look.flat) {
            halo({250,213},237,33,0x9d96bb,.19);
            halo({436,218},62,38,0xd4b5bc,.14);
        }
        if(!look.flat)for(int j=0;j<1750;++j) {
            double x=rng.between(0,488),y=rng.between(221,313);
            double len=rng.between(1,10),wind=std::sin(x/68)+.09*len;
            Point s{x,y};
            blade(s,s+Point{wind,-.58*len},s+Point{wind*2.7,-len},
                  rng.between(.3,2),j%4?0x95e7d4:0x10194d,rng.between(.05,.3)*range(y,213,236));
        }
    }
    void willow() {
        // Crooked branches are drawn in front of the lunar disc.
        Color bark=0x13112c;
        move(456,-2);line(467,-2);curve(462,47,471,58,488,42);
        line(490,49);curve(479,57,468,56,472,75);
        curve(468,107,486,141,474,159);
        curve(469,168,477,187,494,194);
        line(482,202);curve(445,185,460,177,439,184);
        line(452,167);curve(462,131,445,123,440,115);
        curve(446,116,451,120,453,119);
        line(452,66);line(458,89);line(460,34);close();fill(bark);
        band({461,122},{439,102},{435,103},{430,88},3.8,2.7,1.8,.4);fill(bark);
        band({464,97},{477,101},{478,83},{490,86},3,1.7,1,1.1);fill(bark);
        move(444,-5);curve(443,12,430,15,445,35);curve(456,50,413,57,437,71);
        curve(451,80,448,65,440,73);curve(435,76,433,68,426,76);
        curve(418,86,450,82,438,100);
        curve(431,111,429,95,423,109);stroke(3.8,0x352544);
        move(427,-3);curve(424,23,422,41,434,31);curve(439,20,429,20,433,-3);
        move(442,38);curve(435,48,438,24,435,19);
        move(432,104);curve(427,107,433,117,423,114);curve(419,114,419,122,426,123);
        move(432,107);curve(427,112,439,110,436,118);
        move(470,-3);curve(488,8,473,24,491,25);stroke(1.7,0x422c4a);
        if(!look.flat){
            move(455,136);curve(458,129,455,105,455,93);stroke(1.9,0xffc483,.53);
            move(465,69);curve(461,58,464,41,460,22);stroke(2.1,0xad7194,.38);
            move(456,105);curve(469,138,452,154,462,171);stroke(2.2,0x241e41);
        }
    }
    void trunk() {
        Color bark=0x090924;
        move(-3,-2);line(86,-2);curve(50,1,57,18,30,41);
        curve(44,38,55,22,72,28);curve(65,36,59,57,37,66);
        curve(17,74,14,92,21,105);curve(31,103,39,96,51,93);
        curve(47,101,29,115,25,121);
        curve(44,159,21,179,45,194);
        curve(59,210,30,220,24,241);
        curve(12,276,32,296,37,286);
        curve(59,258,69,294,57,302);
        curve(51,295,51,280,40,301);
        curve(63,294,68,310,70,319);
        curve(38,294,32,320,37,329);
        curve(23,320,18,311,21,340);line(15,362);line(-3,362);close();
        if(look.flat)fill(bark);
        else {
            Gradient tree(-3,100,51,100);
            tree.at(0,0x080821);tree.at(.4,0x15112e);tree.at(.71,0x32244b);tree.at(1,0x0a0922);
            fillEdge(tree,1.5,0x090823);
            Gradient gleam(5,0,20,242);
            gleam.at(0,0xb181b0);gleam.at(.4,0x825697);
            gleam.at(.75,0x6d679d);gleam.at(1,0x7ad5dc);
            move(41,-3);curve(44,35,12,56,10,76);
            curve(-2,104,32,130,25,166);
            curve(23,190,28,205,4,219);
            curve(28,198,18,174,20,162);
            curve(24,132,-11,104,5,77);curve(7,62,37,29,41,-3);fill(gleam);
            move(40,8);curve(36,40,18,44,10,77);
            move(24,125);curve(30,145,37,150,27,180);
            move(4,205);curve(22,177,11,153,7,141);
            move(13,245);curve(4,292,37,312,19,348);stroke(1.4,0xac91c6,.53);
            band({12,95},{15,65},{33,62},{57,43},1,5.,2.5,.2);fill(0x473562);
            band({33,54},{50,34},{54,43},{75,27},1,3.2,4.,0);fill(0x110f2d);
            move(17,242);curve(18,262,31,288,41,282);curve(55,265,66,283,60,293);
            curve(51,270,44,300,34,297);curve(24,295,14,273,17,242);fill(0x5998af);
            move(2,269);curve(5,300,33,309,20,334);curve(27,305,4,309,2,269);fill(0x366782);
            oval(38,205,8,12,-19);fill(0x608099);
            oval(39,204,6,8,-24);fill(0x15112f);
            move(29,192);curve(25,212,41,220,43,209);stroke(2,0x96d5d6,.72);
        }
    }
    void stone(int index) {
        // Each slab has its own cap, bevel, front, weathering and contact shadow.
        bool middle=index==1;
        Layer local(c);
        if(index==2){shift(471,0);scale(-1,1);}
        if(!look.flat)halo({middle?234.:135.,311},middle?111:87,36,0x03071b,.91);
        if(middle)poly({{188,204},{280,204},{279,323},{193,323}});
        else poly({{77,210},{152,211},{166,296},{95,294}});
        if(look.flat)fillEdge(0x394375,1.3,pen);
        else {
            Gradient face(135,201,144,312);
            face.at(0,middle?0x3b456d:0x48557d);face.at(.43,middle?0x303c66:0x3f4d77);
            face.at(.88,0x19264c);face.at(1,0x111735);
            fillEdge(face,1.4,0x161736);
        }
        if(!middle) {
            poly({{152,211},{165,201},{181,287},{166,296}});
            if(look.flat)fillEdge(0x78a1ac,1.,pen);
            else{
                Gradient side(166,206,181,290);
                side.at(0,0xc2ded1);side.at(.22,0x72a7b4);side.at(.8,0x427995);side.at(1,0x1e395a);
                fillEdge(side,1.1,0x213052);
                band({154,211},{157,225},{160,256},{166,291},2,2,.9,.4);fill(0xa4d8c9,.57);
                poly({{159,248},{164,242},{166,235},{172,228},{166,240},{165,245}});
                fill(0x162745,.84);
                lineTo({160,249},{165,245},.86,0xd0f3d4,.46);
            }
            poly({{91,289},{165,294},{181,286},{182,300},{167,310},{95,304}});
            fillEdge(0x151e3a,1,0x0a0f28);
            move(91,290);line(165,295);line(180,287);stroke(1.3,0x627999);
            poly({{87,221},{142,222},{154,282},{99,282}});
            fillEdge(0x313b63,1.1,0x28335b,.42);
            move(87,221);line(99,283);line(154,282);stroke(.94,0x8fb0be,.23);
            if(!look.flat){
                // Weathered incision marks. The lettering in the scan is indistinct.
                Random cut{index==0 ? 715u : 429u};
                for(int j=0;j<5;++j) {
                    double y=234+j*8.6, start=96+j*1.6+(j?cut.between(1,6):0);
                    double end=140+j*1.6-(j?cut.between(1,9):0);
                    for(double x=start;x<end;x+=cut.between(2,4.3)){
                        double h=cut.between(1.45,j?3.9:5.3),w=cut.between(1.,2.6);
                        double a=cut.between(.08,.27);
                        lineTo({x-.2*h,y-h},{x,y},.97,0x111b38,a);
                        if(cut.next()>.5)lineTo({x,y},{x+w,y},.77,0x141b3b,a);
                        if(cut.next()>.49)lineTo({x-.2*h,y-h},{x+w-.2*h,y-h},.8,0x101a37,a);
                        if(cut.next()>.7)lineTo({x+.6,y+.7},{x+w,y+.7},.53,0xacc9ce,.13);
                    }
                }
            }
            poly({{77,210},{86,200},{165,201},{152,211}});
        } else poly({{188,204},{197,197.5},{275,199},{280,205}});
        if(look.flat)fillEdge(0xffefbb,1.25,pen);
        else{
            Gradient top(86,205,279,205);
            top.at(0,0xadd9d5);top.at(.31,0xffedc6);top.at(.69,0xfff4cf);top.at(1,0xffe4a7);
            fillEdge(top,1.45,0x151432);
            if(middle){
                lineTo({189,207},{191,285},1.1,0x5e7f9c,.54);
                lineTo({277,206},{278,271},1.2,0x927c9e,.37);
            }
        }
    }
    void thicket() {
        rng.state=2647963069u;
        Gradient shade(0,262,0,357);shade.at(0,0x0a0e2a,0);shade.at(.58,0x06091f,.95);
        shade.at(1,0x03051a);
        if(!look.flat)paint(shade);
        else {cairo_rectangle(c,0,304,488,57);fill(0x10112f);}
        if(!look.flat) {
            halo({185,307},133,31,0x03051b,.89);
            halo({309,314},119,23,0x020518,.78);
        }
        for(int j=0;j<500;++j){
            double x=rng.between(0,498);
            double y=rng.between(305,366)+14*std::sin(.04*x+.1);
            if(x>169&&x<287)y+=18;
            double h=rng.between(4.,32.)*(x>390?1.4:.88);
            double lean=rng.between(-11,12)+.09*h;
            band({x,y},{x+lean*.09,y-h*.52},{x+lean*.63,y-h*.85},{x+lean,y-h},
                 rng.between(1.2,4.6),1.65,1.1,.02,8);
            fill(j%7==0?0x233861:0x060821,j%7==0?.38:.92);
        }
        for(Point p: {Point{50,283},{72,289},{158,316},{285,325},{379,309},{458,274}}) {
            for(int j=0;j<20;++j) {
                double end=rng.between(-20,17),h=rng.between(6,21);
                band(p,{p.x+end*.15,p.y-h*.7},{p.x+end*.55,p.y-h},{p.x+end,p.y-h*.87},
                     2,1.6,.88,0.,7);fill(0x070b24,.91);
            }
        }
    }
    void background() {
        heavens();farGround();willow();stone(0);stone(1);stone(2);thicket();trunk();
    }
    void twig(double f) {
        // A gust bends the two strands. They pass IN FRONT of the skull at the vault.
        double wave=(f-2110)*pi/8.;
        band({27,49},{39,45},{60,41},{66,44},3.3,3.,2.,1.1);fill(0x130f2c);
        Wind(f).fork(*this);
        for(int i=0;i<6;++i){
            double x=301+i*12,y=-14+5*i+3*std::sin(i+wave);
            move(x-10,-2);line(x,y);stroke(1.4,0x13112e);
            oval(x,y,5,8,25+12*std::sin(wave+i));fill(0x100d29);
        }
        move(165,-1);curve(191,12,202,13,231,-4);stroke(1.8,0x130f2e);
        oval(179,6,9,4.5,21);fill(0x0e0c26);
    }
};

// Deterministic paper grain. Applied to the set once, in world coordinates.
// The surface is still visible through moving gaps, never resampled from a cat.
inline void paper(Sheet& set) {
    auto pixels=set.data();
    const int stride=cairo_image_surface_get_stride(set.surface);
    Random rng{0x87432};
    double scale=set.width/488.;
    std::array<float,128*128> lattice;
    for(float& p:lattice)p=float(rng.between(-1,1));
    auto grain=[&](double x,double y) {
        int i=int(x),j=int(y);
        auto v=[&](int a,int b){return lattice[(a&127)+128*(b&127)];};
        return lerp(lerp(v(i,j),v(i+1,j),ease(x-i)),
                    lerp(v(i,j+1),v(i+1,j+1),ease(x-i)),ease(y-j));
    };
    for(int j=0;j<set.height;++j){
        auto p=pixels+j*stride;
        for(int i=0;i<set.width;++i,p+=4){
            double x=i/scale,y=j/scale;
            double value=grain(x*.058,y*.073)*3.+grain(x*.17,y*.167)*1.7+
                         grain(x*.52,y*.62)*1.15+(rng.next()+rng.next()-1)*3.;
            value*=.35+.65*range(p[1],4,63);
            for(int k=0;k<3;++k)p[k]=std::uint8_t(std::clamp(std::lround(p[k]+value),0L,255L));
        }
    }
    cairo_surface_mark_dirty(set.surface);
}
} // namespace cats
