#pragma once
#include "curves.hpp"

namespace four_faces {

struct Cemetery: Pencil {
    using Pencil::Pencil;
    // Layers are built on empty camera positions, never from an actor's
    // silhouette. Foreground stones paint over passing bones separately.
    void face(Loop corners,Point from,Point to,Color start,Color stop,
              Color grey,double border=.75) {
        m(corners[0]);for(size_t i=1;i<corners.size();i++)l(corners[i]);close();
        if(flat)fillEdge(grey,border,0x343434);
        else{
            Gradient field(from.x,from.y,to.x,to.y);
            field.at(0,start);field.at(1,stop);fillEdge(field,border,0x17132d);
        }
    }
    void sky(Sheet& sheet,bool nearView) {
        double end=nearView?246:158;
        if(flat){
            Gradient g(0,0,0,end);g.at(0,0x414141);g.at(1,nearView?0x848484:0x727272);
            paint(g);return;
        }
        // Compose the three washes in floating point. Rounding a second
        // translucent pass over an already quantised sky leaves broad
        // rings on either side of the empty hold.
        auto noise=[](uint32_t x,uint32_t y) {
            uint32_t z=x*0x93ca59bdu+y*0xe8cb27d7u+0x881ce29u;
            z^=z>>16;z*=0x85ebca6bu;z^=z>>13;z*=0xc2b2ae35u;z^=z>>16;
            return (z>>8)*(1./16777216.)-.5;
        };
        auto weight=[](double x,double y,double rx,double ry) {
            double s=std::sqrt(x*x/(rx*rx)+y*y/(ry*ry));
            if(s<.38)return 1.-s*.41/.38;
            if(s<.76)return .59-(s-.38)*.47/.38;
            return std::max(0.,.12-(s-.76)*.5);
        };
        paint(0x332755);
        auto* dst=reinterpret_cast<uint32_t*>(sheet.data());
        const double px=360./sheet.height;
        for(int y=0;y<sheet.height && y*px<=end+10;++y){
            double v=(y+.5)*px;
            double t=unit((v+13.)/(end+13));
            Color first=t<.28?0x201846:t<.62?0x37265b:0x57407a;
            Color last=t<.28?0x37265b:t<.62?0x57407a:0x937095;
            double u=t<.28?t/.28:t<.62?(t-.28)/.34:(t-.62)/.38;
            for(int x=0;x<sheet.width;++x) {
                const double h=(x+.5)*px;
                double a=weight(h-105,v-end*.74,293,end)*.195;
                double b=weight(h-440,v-end*.72,196,end)*.21;
                double d=weight(h-279,v-end*.89,192,end*.66)*.12;
                // A spatial, frame-independent threshold follows neither
                // the actor nor a codec block restart. Keep it off the ink.
                double delta=noise(x,y)*1.34+noise(x/2+35,y/2)*.7+noise(x/4,y/4+79)*.49;
                uint32_t pixel=0xff000000u;
                for(int bit:{0,8,16}){
                    auto component=[&](Color col){return double((col>>bit)&255);};
                    double z=lerp(component(first),component(last),u);
                    z=lerp(z,component(0xfb9ea5),a);z=lerp(z,component(0x3a4fa4),b);
                    z=lerp(z,component(0xf9a6a9),d);
                    pixel|=uint32_t(z+delta+.5)<<bit;
                }
                dst[y*sheet.width+x]=pixel;
            }
        }
        cairo_surface_mark_dirty(sheet.surface);
    }
    void verge(bool nearView) {
        const double start=nearView?224:122;
        if(nearView) {
            move(-1,175);curve(63,184,124,224,193,224);
            curve(287,229,336,227,399,208);line(489,178);
        } else {
            move(-1,141);curve(40,132,84,110,115,116);
            curve(236,134,273,130,354,113);line(489,86);
        }
        line(489,361);line(-1,361);close();
        if(flat)fill(0x969696);
        else {
            Gradient g(0,start-32,0,365);
            g.at(0,0x665784);g.at(.23,0x8479a1);g.at(.54,0x567c98);
            g.at(.76,0x365674);g.at(1,0x172743);fill(g);
            if(nearView) {
                halo({109,255},143,105,0xd7d6c6,.48);
                halo({334,267},132,86,0xc5cbd1,.34);
                halo({457,340},147,143,0x060925,.75);
            }else {
                halo({398,161},211,89,0xe2b3bf,.31);
                halo({353,285},241,61,0xc2c2d6,.45);
                halo({198,270},119,53,0x161333,.43);
                halo({56,337},133,75,0xa9a5ca,.35);
                halo({34,262},65,50,0x0a0820,.36);
            }
        }
    }
    void hedge(const Ground& a) {
        wash(a[0],flat?0x393939:0x33244e,.86);
        wash(a[1],flat?0x252525:0x181337,.76);
        wash(a[2],flat?0x111111:0x090721,.91);
        wash(a[3],dark(),.36);
    }
    void lawn(const Ground& a) {
        wash(a[4],flat?0xbcbcbc:0xb9b5c7,.057);
        wash(a[5],flat?0x353535:0x231740,.089);
        wash(a[18],dark(),.113);
        wash(a[19],flat?0xe2e2e2:0xe9e1e0,.14);
        wash(a[6],flat?0x303030:0x1d193b,.55);
        wash(a[7],flat?0x171717:0x080820,.82);
        wash(a[8],flat?0xd8d8d8:0xdddcdf,.18);
        wash(a[9],flat?0xdddddd:0xfce3cf,.19);
        wash(a[10],dark(),.17);
        wash(a[11],dark(),.25);
        wash(a[12],flat?0xe1e1e1:0xffe3bd,.27);
    }
    void highTwigs(){
        // Through the gap between the two distant leaves the fork fades
        // under the sky. Keep both return curves behind the upright.
        move(275,-1);curve(283,16,278,26,291,32);
        move(301,49);curve(324,40,319,28,317,22);
        curve(326,21,333,30,338,9);
        move(318,24);curve(318,14,331,20,339,3);
        move(339,0);curve(335,11,337,18,346,24);
        curve(352,29,353,20,351,15);
        move(342,5);curve(339,17,351,10,355,19);
        move(351,17);curve(360,20,366,12,369,11);
        stroke(1.39,dark(),.52);
        move(333,45);curve(349,39,342,25,349,16);
        move(327,41);line(334,33);move(341,18);line(345,30);
        stroke(1.85,dark(),.59);
    }

    void weeds(bool closeUp) {
        // Dark banks on the near side of the rail. Each blade follows
        // an observed taper or a broad unresolved mass of the painting.
        if(closeUp){
            halo({143,211},35,18,dark(),.33);
            loop({{119,218},{122,199},{128,201},{130,195},{131,203},{136,194},
                {139,198},{145,183},{145,198},{153,194},{151,204},{155,205},
                {163,198},{160,209},{167,205},{165,216},{162,222},{149,217},
                {144,223},{138,217},{132,225},{128,219},{122,224}},.072);
            fill(dark(),.47);
            blade({123,222},{124,210},{131,195},2.5,dark(),.42);
            blade({133,218},{140,201},{144,182},3.3,dark(),.48);
            blade({135,214},{146,199},{153,194},3.1,dark(),.5);
            blade({147,223},{156,204},{163,197},2.6,dark(),.47);
            blade({161,219},{163,217},{167,204},3.6,dark(),.41);
            // Two fine trees appear above the right rail. Behind the
            // crossbar the taller one narrows to one point.
            loop({{341,217},{347,208},{347,202},{350,203},{353,193},{355,201},
                {358,198},{359,210},{365,214},{354,220}},.085);
            fill(dark(),.32);
            loop({{371,208},{378,196},{380,199},{387,184},{389,175},{390,185},
                {393,191},{396,185},{398,194},{408,188},{407,198},{398,201},
                {390,218},{377,213}},.075);
            fill(dark(),.33);
            move(389,205);curve(388,195,390,182,389,176);
            move(351,215);line(353,194);stroke(1.08,dark(),.22);
        }else {
            halo({422,181},52,28,dark(),.39);
            loop({{400,187},{405,174},{409,182},{412,176},{411,185},{419,180},
                {420,189},{426,187},{425,192},{437,180},{433,196},{426,193},
                {414,195},{413,191},{407,197}},.08);
            fill(dark(),.33);
            blade({410,205},{413,200},{419,186},3,dark(),.35);
            blade({428,193},{430,184},{438,180},2.6,dark(),.55);
            blade({442,199},{448,185},{448,178},2.2,dark(),.49);
        }
    }

    void groundCover(){
        // Hide the base of the stone under the actual projecting tips.
        loop({{68,293},{78,279},{82,282},{89,266},{88,279},{96,266},
             {98,273},{106,267},{106,275},{120,263},{110,283},{94,292}},.1);
        fill(dark(),.56);
        blade({77,287},{86,271},{90,257},2.,dark(),.68);
        blade({82,290},{84,273},{95,261},2.7,dark(),.64);
        blade({89,288},{92,271},{104,263},2.1,dark(),.67);
        blade({103,277},{113,260},{113,249},2.9,dark(),.56);
        blade({105,285},{111,264},{131,248},2.,dark(),.6);
        blade({110,288},{117,269},{128,263},3.1,dark(),.77);
    }

    void distance() {
        // Rails, then the two little slabs beyond the left shoulder.
        move(28,125);curve(56,119,88,117,108,114);
        move(110,114);curve(129,125,215,124,229,128);
        move(106,122);curve(153,134,201,131,223,138);
        stroke(2.76,flat?0xb5b5b5:0xd6b1bb,.62);
        lineTo({110,105},{103,131},3.,flat?0xb0b0b0:0xceabb6,.81);
        lineTo({114,105},{107,133},2.6,flat?0xa2a2a2:0xceabb6,.65);
        lineTo({358,113},{395,106},4.,dark(),.8);
        lineTo({394,94},{395,119},6.2,dark(),.87);
        face({{67,108},{81,103},{84,104},{80,130},{66,132}},{67,104},{81,130},0x362853,0x1b1334,0x383838);
        face({{84,104},{91,108},{86,127},{80,130}},{84,105},{88,128},0xa589ad,0x5f547e,0x919191);
        face({{40,136},{49,132},{53,159},{43,157}},{45,132},{48,161},0x211935,0x372958,0x282828);
        face({{49,132},{59,127},{65,150},{53,159}},{50,129},{61,155},0xbcacc6,0x746c97,0xaaaaaa);
        face({{38,135},{53,127},{59,127},{49,132}},{40,137},{60,125},0xffe7c4,0x999bb9,0xc4c4c4);
        face({{299,92},{315,89},{323,118},{308,119}},{300,89},{318,117},0xa99dba,0x75638e,0x999999);
        face({{397,94},{409,91},{411,119},{399,119}},{401,89},{403,118},0xa18faf,0x897699,0x949494);
        face({{438,98},{445,87},{488,89},{488,111},{467,113}},{450,81},{456,110},0x594978,0x312944,0x525252);
        // Bare low marker, upright and two fallen stones.
        face({{246,117},{279,109},{288,125},{293,159},{253,164}},{262,111},{259,166},0x3a2b55,0x71779d,0x666666);
        face({{279,109},{292,105},{303,142},{300,144},{303,149},{301,159},{292,163},{288,138}},
             {287,107},{300,154},0xc8b5c6,0x9a93ba,0xbcbcbc);
        lineTo({246,117},{292,105},1.6,flat?0xbcbcbc:0xffdeb7);
        lineTo({291,145},{303,142},1.46,0x272543);
        face({{411,95},{437,95},{439,179},{405,169}},{420,90},{435,178},0x2f2448,0x161633,0x323232);
        face({{437,95},{453,96},{459,156},{464,164},{438,168}},{439,98},{448,168},0xa79cb8,0x656b98,0x959595);
        face({{410,95},{436,85},{453,96},{436,94}},{410,96},{452,90},0xcfbbc8,0x89749c,0xbdbdbd);
        face({{404,163},{438,168},{463,162},{461,178},{436,185},{404,175}},{420,162},{448,174},0x28213d,0x66628a,0x444444);
        face({{465,146},{488,142},{489,195},{455,194}},{470,145},{472,195},0x3d305a,0x151331,0x454545);
        face({{314,187},{341,172},{368,171},{342,191}},{334,175},{341,194},0xe2cbca,0x9da5c3,0xc3c3c3);
        face({{314,187},{342,191},{344,198},{320,193}},{311,181},{345,199},0x604d71,0x252242,0x424242);
        // The tall broken stone stands behind every bounce.
        face({{133,149},{157,149},{174,222},{149,216}},{141,148},{161,221},0x2a2143,0x12122f,0x252525);
        face({{157,149},{195,130},{201,163},{197,167},{202,169},{207,201},{174,221}},
             {169,135},{194,211},0xe1c4c6,0x8b93b4,0xbcbcbc);
        face({{133,149},{175,130},{195,130},{157,149}},{158,131},{164,150},0xffedcb,0xb5adc8,0xd4d4d4);
        face({{145,216},{173,221},{174,246},{140,233}},{146,217},{167,255},0x35294a,0x12112f,0x262626);
        face({{173,221},{206,200},{221,204},{220,216},{186,246},{174,246}},
             {181,211},{194,245},0xc6b6c5,0x828caa,0xa5a5a5);
        lineTo({174,225},{221,204},.89,dark(),.69);
        move(201,162);line(197,165);line(196,174);line(189,182);stroke(1.,dark(),.75);
        face({{317,344},{345,332},{422,353},{410,361},{320,361}},{337,338},{417,357},0xd5c8cd,0x888ab0,0xb3b3b3);
        face({{317,344},{383,361},{319,361}},{318,344},{371,360},0x0d0c22,0x191531,0x1a1a1a);
    }
    void farFence() {
        // Tree at the left crop. The very thin terminal twigs run
        // behind the measured fork where it fades into the sky.
        move(-1,39);curve(10,57,14,94,16,142);line(23,137);
        line(26,178);line(-1,189);close();fill(flat?0x363636:0x191332,.68);
        move(22,172);curve(21,127,26,82,21,62);line(23,46);
        move(22,139);curve(43,114,28,56,36,53);
        curve(36,39,35,20,35,3);
        move(37,104);curve(55,94,65,69,59,23);line(60,5);
        move(59,53);line(51,49);line(48,19);line(45,1);
        move(36,58);line(28,41);line(28,12);line(21,0);
        move(33,123);line(44,119);line(50,104);stroke(1.13,dark(),.57);
        lineTo({24,169},{131,205},6,dark(),.81);
        lineTo({30,193},{83,165},5,dark(),.84);
        lineTo({63,158},{54,200},6,dark(),.8);
        lineTo({337,221},{442,183},4.8,dark(),.78);
        face({{60,225},{71,187},{96,181},{84,221}},{69,186},{76,222},0x271a3e,0x171431,0x252525);
        face({{96,181},{105,186},{96,224},{82,226}},{97,182},{87,229},0xddbec2,0x8799bb,0xb3b3b3);
        face({{393,225},{403,197},{425,192},{431,220}},{417,191},{411,225},0x4f426b,0x221939,0x3a3a3a);
        face({{402,198},{431,191},{433,198},{409,201}},{402,191},{433,201},0xb4a8bd,0x8782a5,0x949494);
        // Left and right slabs project differently into the lower tier.
        face({{0,189},{36,192},{6,211},{0,209}},{0,190},{16,211},0xf5e0ca,0xb2adcc,0xd5d5d5);
        face({{0,209},{6,211},{39,317},{0,314}},{1,208},{12,320},0x81789b,0x3e4265,0x787878);
        face({{6,211},{36,192},{41,223},{64,300},{39,317}},{17,200},{57,308},0xe1c8c5,0x8f9dbc,0xc5c5c5);
        face({{0,314},{39,317},{71,318},{68,354},{0,351}},{12,312},{55,339},0x28213d,0x606c9a,0x535353);
        face({{39,317},{63,301},{72,304},{71,318}},{54,302},{67,318},0x9ea4bb,0xd5c1bd,0xbdbdbd);
        face({{469,185},{488,183},{488,205}},{471,191},{488,196},0xf0d7c2,0x9395af,0xbbbbbb);
        face({{435,316},{469,185},{488,205},{459,325}},{477,187},{438,324},0x9082a2,0x4d587a,0x777777);
        face({{459,325},{488,205},{489,324}},{484,250},{464,320},0x242037,0x14122e,0x252525);
        face({{416,322},{435,316},{459,325},{489,322},{489,361},{416,361}},
             {425,323},{480,339},0x666d95,0x191934,0x363636);
        lineTo({417,322},{453,335},.97,dark());
        lineTo({453,335},{489,332},1.,dark());
        lineTo({453,335},{451,361},1.,dark());
    }
    void leftContour(){
        move(35,184.9);line(101.8,170.1);line(121,177.25);line(113.4,197);
        line(111.9,226);line(114,231);line(113,274);line(66,296);
        line(46,299);line(35,285);line(30.8,214);line(32,191);close();
    }
    void middleContour(){
        move(170.6,202.3);line(191,190.2);line(282.2,190.5);line(301.5,203.5);
        line(301.8,211.2);line(299.9,216);line(300,231);line(299,247);
        line(295.6,252.8);line(298.4,256.4);line(297.8,279);line(299,331);
        line(287,348);line(173,355);line(173.8,322);line(172,314);line(174.4,303);
        line(173.1,254);line(175,249);line(172.5,245);line(172.5,220);line(170.2,210);close();
    }
    void outside(bool closeUp) {
        cairo_rectangle(c,0,0,488,360);
        if(closeUp)middleContour();else leftContour();
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);clip();
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
    }
    void slab(const Ground& a,bool closeUp) {
        if(closeUp) {
            middleContour();
            Gradient g(240,196,232,353);
            g.at(0,0x53496a);g.at(.33,0x403b61);g.at(.72,0x2d3454);g.at(1,0x17152f);
            if(flat)fillEdge(0x464646,1.,dark());else fillEdge(g,1.,outline);
            face({{170.6,202.3},{191,190.2},{282,190.5},{301.5,203.5},{282,203.9},
                   {267,205.7},{256,204.7},{220,205.3},{190,203.9}},
                 {195,189},{291,204},0xf0dbbf,0xa6adc6,0xc6c6c6);
            move(297,252);line(286,257);line(283,262);line(271,271);line(272,275);
            move(173,301);line(192,301);line(199.2,292);stroke(1.1,dark(),.78);
            // Faint incisions are represented as relief, without guessing
            // a typeface, names or dates from a deteriorated inscription.
            wash(a[20],dark(),.34);wash(a[21],dark(),.31);
            wash(a[22],flat?0x747474:0xaeb8bf,.14);
        }else{
            leftContour();
            Gradient g(33,180,52,306);
            g.at(0,0x30264c);g.at(1,0x0d0b26);
            if(flat)fillEdge(0x222222,1.1,dark());else fillEdge(g,1.1,outline);
            face({{65,193},{121,177.25},{113.4,197},{111.9,226},{114,231},
                {113,274},{66,296},{62,242}}, {68,183},{100,284},
                0xd5b8c3,0x7888b1,0xb7b7b7);
            face({{35,184.9},{101.8,170.1},{121,177.25},{65,193}},
                 {59,177},{115,184},0xffedcc,0xb9b2ca,0xd5d5d5);
            move(113.6,197);line(110,199);line(108,205);line(104.8,207);
            stroke(.9,dark(),.75);
            wash(a[20],dark(),.46);wash(a[21],dark(),.43);
            wash(a[22],flat?0xe5e5e5:0xf6deb9,.19);
        }
    }
    void paintSet(Sheet& base,const Ground& a,bool closeUp) {
        sky(base,closeUp);verge(closeUp);hedge(a);
        if(closeUp) {
            weeds(true);
            farFence();
        }else{
            highTwigs();
            distance();
            weeds(false);
        }
        {
            Layer terrain(c);
            if(closeUp) {
                // Keep the cap's reflected light on its own plane.
                move(0,150);line(117,181);line(167,211);line(186,223);
                line(304,226);line(398,196);line(488,139);line(488,360);
                line(0,360);close();clip();
            }
            lawn(a);
        }
        slab(a,closeUp);
        // The bed is in front of the bevel. Its blades are measured
        // independently from the upright face and the lettering.
        if(closeUp){
            halo({232,358},104,35,dark(),.62);
            halo({269,344},42,22,dark(),.43);
        }else{
            halo({81,291},72,29,dark(),.63);
            halo({110,275},39,27,dark(),.54);
            groundCover();
        }
        wash(a[16],dark(),.57);
        wash(a[17],dark(),.61);
        wash(a[13],dark(),.36);
        wash(a[14],dark(),.51);
        wash(a[15],flat?0xc8c8c8:0x878eae,.24);
        Layer light(c);
        if(closeUp)cairo_rectangle(c,215,343,67,17);
        else cairo_rectangle(c,87,292,80,32);
        clip();
        wash(a[15],flat?0xd8d8d8:0xf6d8b6,.71);
    }
};
} // namespace four_faces
