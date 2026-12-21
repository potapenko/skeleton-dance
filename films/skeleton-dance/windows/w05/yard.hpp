#pragma once
#include "night.hpp"

namespace midnight {
struct Yard : Inks {
    using Inks::Inks;
    void rail(Point a,Point b,double w){
        lineTo(a+Point{0,1},b+Point{0,1},w+1.43,tone(0x382b54,50));
        lineTo(a,b,w,tone(0xbec2ba,172));
        lineTo(a-Point{0,w*.39},b-Point{0,w*.39},.68,tone(0xffe6be,205));
    }
    void fence(){
        for(auto ends:{std::pair<Point,Point>{{29,190},{114,211}},{{114,211},{178,203}},
                      {{180,201},{244,217}},{{244,217},{270,221}}}){
            auto [a,b]=ends;rail(a,b,1.8);
            rail({a.x-1,a.y+8.5},{b.x+1,b.y+7.1},1.51);
            rail({a.x-2,a.y+13.1},{b.x,b.y+11.8},1.16);
        }
        rail({45,209},{61,184},1.8);rail({50,189},{59,218},1.7);
        rail({105,231},{121,202},1.84);rail({110,204},{125,231},2.02);
        rail({185,201},{174,192},1.6);rail({175,212},{189,193},2.2);rail({174,192},{190,230},2.14);
        rail({238,228},{251,209},1.75);rail({239,209},{248,228},1.9);
    }
    void slab(double x,double y,double w,double h,double turn,double side,bool bright){
        Layer save(c);
        shift(x,y);rotate(turn);
        Gradient g(0,0,w,h);
        g.at(0,bright?0xc2d4cf:0x8a819e);g.at(.6,bright?0xaabcc3:0x777499);
        g.at(1,bright?0x7c95ae:0x495779);
        poly({{-side,.8},{0,0},{w,-.6},{w+.7,h},{-side+.35,h+1}});
        washEdge(g,bright?167:109,.84,tone(0x26203e,39));
        poly({{-side,.8},{-.45,.2},{1.2,h},{-side+.35,h+1}});fill(tone(0x30274b,38));
        lineTo({.45,.32},{w-1,-.26},.76,tone(bright?0xffeec8:0xb6a5aa,bright?198:126));
    }
    void earth(){
        Gradient ground(141,195,135,358);
        ground.at(0,0x4d5079);ground.at(.19,0x8c93a6);ground.at(.46,0x526590);
        ground.at(.74,0x2f446d);ground.at(1,0x151735);
        move(-5,206);curve(94,199,147,217,186,222);line(492,223);
        line(492,365);line(-5,365);close();wash(ground,103);
        haze({104,226},122,63,0xbdd9ca,.71);
        haze({445,306},245,62,0x85c4cc,.57);
        haze({207,266},161,58,0x73beba,.47);
        fence();
        slab(51,222,9,14,5,4,true);slab(68,220,6.2,12,8,3.7,true);
        slab(68,231,6.2,11,-3,3.9,true);slab(97,222,7.5,15,-7,4,true);
        slab(120,221,8.6,14,12,3.9,true);slab(150,225,8,12,2,4,true);
        slab(170,219,7.4,15,-1,6.8,true);slab(230,224,8.6,13,-9,4.7,true);
        poly({{195,240},{198,201},{204,192},{210,199},{212.4,241}});
        fillEdge(tone(0x55547b,83),1.1,tone(0x352645,49));
        poly({{204,192},{210,199},{212,240},{206,240}});fill(tone(0xb0bccc,160));
        poly({{198,201},{204,192},{204,200}});fill(tone(0xe2d5bb,180));
        Gradient bank(148,222,146,251);
        bank.at(0,0x95c0c1,0);bank.at(.55,0x929ead,.84);bank.at(1,0x8993ad,0);
        if(!flat){
            poly({{27,221},{261,226},{298,255},{26,254}});fill(bank);
        }
        for(auto p:{Point{82,253},Point{125,254},Point{170,255}}){
            arc(p,p+Point{27,9},p+Point{59,10},p+Point{106,30},7.7,tone(0xc2ddd2,187),.67);
            arc(p-Point{7,-1},p+Point{26,13},p+Point{57,16},p+Point{88,28},6,tone(0x34345b,58),.48);
        }
        slab(80,237,12,16,.7,4.3,true);slab(123,237,13,17,1.2,5.5,true);
        slab(167,233,17,22,-2.1,8.9,true);
        // The lower edge of the church lies in continuous shadow.
        move(229,243);curve(283,234,349,242,488,238);line(494,277);
        curve(411,284,364,285,303,269);curve(271,255,250,260,229,243);
        fill(tone(0x292549,42));
        grass(91,368,255,253,17,6,0x292843,0x423958,860);
    }
    void grass(unsigned seed,double x,double y,double w,double slope,double length,Color lo,Color hi,int count){
        if(flat)return;
        Random rng{seed};
        for(int j=0;j<count;++j){
            double u=rng.between(-.5,.5);
            double wave=std::sin(u*w*.11)+1.5*std::sin(u*w*.043+.8);
            Point p{x+w*u,y+slope*u+rng.between(-.39,.85)*length+wave*1.9};
            Point q=p+Point{rng.between(-.1,.51)*length,-rng.between(.32,1.1)*length};
            auto col=blend(lo,hi,rng.next());
            band(p,p+Point{.6,-1},mix(p,q,.74),q,rng.between(.15,.84),.72,.31,0,5);
            fill(col,rng.between(.1,.51));
        }
    }
    void rows(){
        // Skewed cross and the three markers just beyond the path.
        { Layer lean(c);shift(3.4,1.1);
        poly({{314.1,248.4},{322.5,247.1},{322.6,254},{333.6,251.4},{334.6,257.9},
              {325.6,260.5},{329.6,275},{322.4,276},{319.4,262.5},{311.5,265.4},
              {310,259.3},{317,256.3}});
        fillEdge(tone(0xabb8bd,166),1.15,dark());
        lineTo({312,259.7},{318,257.6},.7,tone(0xffdeae,199));
        }
        for(Point p:{Point{400,261},Point{437,259},Point{463,258}}){
            poly({{p.x,p.y+19},{p.x+15,p.y+17},{p.x+55,p.y+30},{p.x+39,p.y+32}});
            fill(tone(0x2f3256,61),.89);
        }
        slab(463.7,258.1,12.1,17.5,6.7,4.4,false);
        slab(436.7,259.1,11.9,20.5,4.1,4.9,false);
        slab(400.8,261.7,14.4,23.7,1.3,6.3,false);
        arc({320,274},{357,276},{393,289},{488,287},5.9,tone(0x98b7c1,160),.52);
        for(int j=0;j<3;++j)grass(211+j,409,286+j*5.,166,9,7.2,0x495d82,0x9cc5c9,504);
        Gradient path(285,268,273,329);
        path.at(0,0xc2c4bd);path.at(.42,0x889eaf);path.at(1,0x59779b);
        move(221,280);curve(257,284,294,278,335,276);curve(357,282,394,296,440,305);
        curve(369,314,304,298,277,297);close();wash(path,137);
        grass(77,319,281,198,4,5.6,0x597d94,0xc5d7cc,489);
        Gradient fall(191,238,180,358);
        fall.at(0,0x6f82a0);fall.at(.43,0x363855);fall.at(1,0x13142c);
        move(14,262);curve(126,246,238,276,325,301);curve(359,314,394,321,463,330);
        curve(481,336,493,330,497,327);line(494,370);line(-4,373);close();wash(fall,58);
        haze({91,265},87,68,0xa3c2be,.57);
        haze({385,325},151,43,0x88c6be,.5);
        haze({387,297},157,35,0x9cc3c8,.51);
        haze({235,284},82,17,0x435473,.36);
        haze({398,342},120,70,0x6e92ac,.69);
        for(unsigned j=0;j<5;++j){
            grass(107+j,134,270+8*j,205,13,12,0x2d3660,0x94a9b9,601);
            grass(451+j,369,290+9*j,268,29,10,0x465379,0x95b3b9,825);
        }
        grass(44,311,304,259,45,11,0x494a70,0x8489a2,1053);
    }

    void epitaph(Point p,double tilt,double w,Color col){
        // Grouping is legible, letter forms are not. Avoid fictitious words.
        Layer keep(c);shift(p.x,p.y);rotate(tilt);scale(w,1);
        for(auto q:{Point{0,1},{2.7,0},{5.5,.4},{8,.2},{11,1.2},{14.9,1.1},{17.2,1.1},
                    {1,8},{6,8},{10,8.5},{14,8},{4,15},{7.5,15},{12,15.8},
                    {4.8,22},{8.9,22},{12.2,22},{14.6,22.7}}){
            double t=std::sin(q.x+q.y*2);
            lineTo(q+Point{.3,t*.4},q+Point{.7*t,1.77+t},1.16,col,.85);
        }
    }
    void stones(){
        // The notch on the middle marker interrupts its right edge.
        poly({{204.6,254},{230,251.6},{232,265.5},{226,269.4},{231.5,269.2},
              {232.5,280},{206,284}});fillEdge(tone(0x879ab1,137),1.2,dark());
        // Keep the side of the stone separate from the much darker wing.
        Gradient cold(204,253,215,284);
        cold.at(0,0x413857);cold.at(.52,0x2e2b4a);cold.at(1,0x2b2847);
        poly({{204.6,254},{213,253},{215,283},{205,285}});wash(cold,39);
        lineTo({227.2,269.5},{231.1,266},1.52,tone(0x29223d,32));
        lineTo({214,254},{229,252.7},.84,tone(0xffdfb8,189));
        grass(311,216,285,29,-.44,4.6,0x242142,0x565979,51);
        // The angled marker behind the spider.
        move(250.5,272.2);curve(250,267,264,263,284,264.5);
        curve(295,264,294,268,297,277);line(302,300);
        line(292,319);line(263,321);close();fillEdge(tone(0x22223d,31),1.2,dark());
        Gradient chalk(270,264,298,319);
        chalk.at(0,0x9794a6);chalk.at(.46,0x85839e);chalk.at(1,0x39466d);
        move(263.4,266.5);line(284.1,264.5);curve(294,264.4,294,270,297.1,277);
        line(301.8,300);line(293,315);line(278,317);close();washEdge(chalk,118,1,dark());
        arc({251,271},{258,263},{277,264},{290,264.4},1,tone(0xf6d9b6,175));
        epitaph({271,274},-5,1.14,tone(0x28233f,35));
        move(283,304);line(290,310);line(290,319);line(282,320);fill(dark());
        // Near slab with a fissure, a recessed face and a small foot.
        Gradient stone(151,263,155,359);
        stone.at(0,0x6a6889);stone.at(.54,0x393657);stone.at(1,0x191830);
        poly({{118,281},{132,265},{165,261},{178,263},{186,280},{185.5,306},{176,316},
              {186,317},{186,349},{121,363}});
        washEdge(stone,58,1.58,dark());
        poly({{118,281},{137.5,285},{141,358},{119,361}});fill(tone(0x16122e,21));
        poly({{119,281},{132,265},{147,268},{137.5,286}});fill(tone(0x656888,101));
        poly({{132,265},{163,261.6},{176,263},{146,268.6}});fill(tone(0xb3bdc2,171));
        lineTo({133,265.1},{164,261.8},1.3,tone(0xffdfb3,209));
        chain({{178,263.6},{146,268.6},{137,286},{140,354}},1.25,tone(0x282341,43));
        move(148,340);line(148,292);curve(148,279,155,278,165,277);curve(177,277,175,293,176,317);
        line(150,335);close();fill(tone(0x292843,37));
        chain({{150,323},{175,316},{185,317.5}},1.8,dark());
        epitaph({153,285},-8,.97,tone(0x121127,20));
        move(39,324);curve(97,277,86,366,181,323);curve(204,294,280,302,300,327);
        curve(323,340,353,348,374,354);
        line(412,368);line(-2,374);close();fill(tone(0x131126,21),.89);
        haze({252,323},102,35,0x090a21,.97);
        haze({282,316},61,31,0x090a21,.77);
        haze({81,336},70,48,0x0a0a23,.84);
        for(unsigned j=0;j<5;++j){
            grass(43+j,90,298+10*j,67,-13,16,0x11112d,0x3a3c54,328);
            grass(72+j,239,303+9*j,105,17,11,0x080922,0x232340,461);
        }
        grass(89,217,299,60,17,10,0x141634,0x494769,220);
        grass(131,247,323,176,5,20,0x0d0c22,0x292846,916);
        grass(452,340,354,250,21,11,0x0d0c22,0x3b3f62,816);
        grass(88,361,333,121,29,14,0x38466a,0x899fb0,536);
        grass(331,227,351,359,16,12,0x0f0d24,0x282949,1782);
        haze({259,350},160,33,0x080720,.62);
        grass(803,460,329,100,-54,14,0x405b83,0x8bb4bc,640);
        poly({{437,362},{487,339},{497,341},{500,369}});fillEdge(tone(0x818b9d,139),1.3,dark());
        lineTo({445,358},{464,362},1,dark());
    }
    void oak(){
        Gradient body(1,156,66,160);
        body.at(0,0x17132e);body.at(.39,0x211938);body.at(.74,0x100d24);body.at(1,0x2a1935);
        move(-3,30);line(19,12);line(16,-3);line(86,-4);
        curve(80,14,72,29,56,52);curve(52,64,75,55,85,44);
        curve(98,37,79,16,85,-4);line(102,-6);curve(92,13,115,24,100,43);
        curve(113,40,108,20,119,22);curve(138,21,131,36,150,36);
        curve(151,49,133,62,118,51);curve(106,59,83,57,69,73);
        curve(61,79,39,79,40,99);curve(46,114,44,123,53,116);
        curve(69,100,75,130,87,115);curve(92,105,97,96,105,102);
        curve(112,108,121,105,115,111);curve(104,122,98,109,96,117);
        curve(88,134,78,135,69,128);curve(62,125,53,144,55,153);
        curve(67,188,21,211,48,237);curve(56,250,71,249,74,271);
        curve(75,281,64,287,63,296);curve(63,312,55,330,56,343);
        curve(55,353,77,340,74,364);line(-3,366);line(-6,321);
        curve(35,275,-22,266,5,250);curve(32,232,8,214,-1,197);
        line(-4,168);curve(16,155,4,137,-2,121);close();washEdge(body,23,1.66,dark());
        // The rim sinks into wood on both sides of the knot.
        band({54,151},{64,177},{36,205},{38,224},.23,3.82,1.56,0);fill(tone(0xffdeb0,186));
        band({45,127},{48,137},{37,168},{27,197},.34,3,1.76,0);fill(tone(0x4a3554,44));
        band({22,50},{7,94},{43,136},{36,151},.6,5.2,3.3,0);fill(tone(0x483153,42));
        band({40,97},{42,111},{49,117},{48,132},.18,1.1,1.31,0);fill(tone(0xb07c8a,103));
        band({70,2},{68,18},{64,26},{57,39},1.3,2,.27,0);fill(tone(0x51355a,46));
        band({36,225},{44,240},{59,252},{66,262},0,1.74,7,2);fill(tone(0x8e6b80,98));
        band({37,225},{40,239},{49,251},{61,256},0,1.63,1.7,.22);fill(tone(0xf5c5a4,181));
        oval(65.4,270,7.1,13,-19);fillEdge(tone(0xeec49f,185),1.6,tone(0x825877,88));
        oval(65.8,269.6,2.73,5.7,-18);fill(dark());
        band({30,226},{42,260},{35,289},{10,338},0,4.8,6.3,0);fill(tone(0x402948,42));
        arc({70,265},{82,290},{57,275},{56,327},1.03,tone(0x9d7788,91),.72);
        arc({56,336},{53,354},{65,343},{72,351},1.8,tone(0xaa8291,113));
        band({-3,351},{47,330},{55,325},{61,292},.4,3.6,3.3,.5);fill(tone(0x382644,44));
        for(int i=0;i<13;++i){
            double a=.18+i*.092;
            Point p={17+41*std::cos(a),297+44*std::sin(a)};
            lineTo(p,p+Point{-3.4,-2.5},1.62,tone(0x835875,82),.56);
        }
        move(-2,16);curve(23,19,27,39,34,21);line(1,34);fill(dark());
        for(auto p:{Point{159,3},{182,-3},{234,6},{276,4},{292,6}}){
            oval(p.x,p.y,7.3,11.8,13);fill(tone(0x171229,20));
        }
    }
};
} // namespace midnight
