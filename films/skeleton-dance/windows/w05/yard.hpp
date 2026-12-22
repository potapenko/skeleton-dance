#pragma once
#include "oak.hpp"
#include "../../units/depth/fence.hpp"
#include "../../units/depth/marker.hpp"

namespace midnight {
struct Yard : Inks {
    using Inks::Inks;
    void populate(playphraseme::depth::Scene& scene,const playphraseme::depth::Air& mist){
        using namespace playphraseme::depth;
        static constexpr Bounds yard{{-5,168},{495,365}};
        // The stakes and their joints belong to the far bank. The stone
        // beyond the large chip leans independently of the fence.
        scene.add({"upper-bank",Material::soil,.81},yard,[this](const Exposure&){ground();});
        scene.add({"split-rail",Material::timber,0,Relation::planted,"upper-bank"},
                  {{19,161},{299,252}},[this,mist](const Exposure& view){
            const std::array<Support,4> posts{{
                {{54,196},7.9,{{60.3,184.4},{43,213.3},2.45},{{49,187.5},{59.4,218.7},2.9}},
                {{114,210.5},6.25,{{110,204},{125,230},2.27},{{121.1,202.1},{105.5,228.8},2.32}},
                {{181.2,202.8},7.1,{{189.3,192.8},{172.4,213.6},2.46},{{174,191.7},{190.2,231},2.71}},
                {{244.6,217.1},5.95,{{239,209},{250,228},1.97},{{251.3,209.4},{236.8,231.9},2.03}}
            }};
            const std::array<Course,3> rails{{{0,.307,.012},{1.04,.255,.018},{1.76,.206,.021}}};
            Fence fence(c,flat);
            auto light=view.colour(0xd9d9c8,mist),shadow=view.colour(0x322640,mist);
            // The first and last spans leave the picture behind wood or ivy.
            Support left=posts.front(),right=posts.back();
            left.joint={28,188.9};left.spacing=8.45;
            right.joint={270.1,221.8};right.spacing=5.46;
            for(auto course:rails){
                fence.rail(left,posts.front(),course,light,shadow);
                fence.rail(posts.back(),right,course,light,shadow);
            }
            fence.build(posts,rails,light,shadow,0x909ead);
        });
        scene.add({"rear-bed",Material::soil,.704},yard,[this](const Exposure&){swale();});
        Mason stone(c,flat);
        constexpr StonePaint far{0xbfcacc,0x3d344c,0x8396a2,{1.06,.31}};
        constexpr StonePaint pale{0xbdc9ca,0x352d47,0x8b99a2,{1.47,.33}};
        constexpr StonePaint cool{0x75768e,0x292643,0x555875,{1.62,.32}};
        stone.plant(scene,"rear-bed",{"west-end",{46.7,223},{51.5,221.5},{60.5,222.4},
              {{46,236},{59.3,236.8},.6,6109},50.3,.55},far,mist);
        stone.plant(scene,"rear-bed",{"double-behind",{64.2,221.2},{68,220.2},{74.7,220.4},
              {{62,232.9},{72.9,233.4},.68,2147},66,.54},far,mist);
        stone.plant(scene,"rear-bed",{"double-before",{63.7,232.1},{67.6,231.3},{74.2,230.1},
              {{64.7,243.3},{75,242.8},.87,9244},68.8,.46},far,mist);
        stone.plant(scene,"rear-bed",{"left-lean",{93.4,222.2},{97.6,221.4},{104,220.6},
              {{95.4,237.7},{106.6,236.7},.72,7079},99.3,.66},far,mist);
        stone.plant(scene,"rear-bed",{"right-lean",{115.6,221.9},{120.1,220.8},{128.7,221.8},
              {{112.6,235.6},{125.5,236.3},.63,7081},117.8,.54},far,mist);
        stone.plant(scene,"rear-bed",{"between-stalks",{145,226.4},{149.7,225.3},{157.7,224.5},
              {{145.9,237.7},{158.5,237.2},.73,3361},150.5,.6},far,mist);
        stone.plant(scene,"rear-bed",{"partly-hidden",{163.3,219.7},{170.1,218.6},{177.5,218.1},
              {{163.7,234.6},{178.3,233.7},.79,4903},170.6,.55},far,mist);
        stone.plant(scene,"rear-bed",{"east-lean",{225.7,225.4},{230.1,224.2},{238.6,223.2},
              {{227.2,238.9},{240.5,236.2},.86,2805},233,.49},far,mist);
        scene.add({"obelisk",Material::stone,0,Relation::planted,"rear-bed"},
                  {{181,179},{253,262}},[this,mist](const Exposure& z){obelisk(z,mist);});
        scene.add({"nave-bed",Material::soil,.615},yard,[this](const Exposure&){wallShadow();});
        scene.add({"west-bed",Material::soil,.48},yard,[this](const Exposure&){clearing();});
        stone.plant(scene,"west-bed",{"left-stone",{75.2,238.5},{80.1,237.5},{91.9,237.2},
              {{75.9,253.4},{92.4,253.3},1.05,4911},80.5,.78},pale,mist);
        stone.plant(scene,"west-bed",{"middle-stone",{117.2,238.6},{123.2,237.1},{136.8,237.4},
              {{117.7,254.6},{137.5,254.3},1.21,1581},123.7,.83},pale,mist);
        stone.plant(scene,"west-bed",{"tall-stone",{158.6,234.3},{167.7,232.8},{183.7,231.6},
              {{159.5,255.6},{186,254.9},1.17,1509},169,1.13},
              {0xadb9c1,0x2a253f,0x8797a4,{1.47,.33}},mist);

        scene.add({"shaded-bed",Material::soil,.55},yard,[this](const Exposure&){pathShadow();});
        stone.plant(scene,"shaded-bed",{"outer-east",{459.8,258.6},{464,257.4},{475.6,258},
              {{457.6,276.8},{474,276.2},.98,3777},461.9,.79},
              {0x686e87,0x2c2845,0x545773,{1.6,.31}},mist);
        stone.plant(scene,"shaded-bed",{"inner-east",{431.6,259.4},{436.8,258.8},{448.3,259.3},
              {{430.7,279.7},{446.6,280.2},1.05,3901},435.3,.84},cool,mist);
        stone.plant(scene,"shaded-bed",{"nearest-east",{394.7,262.3},{400.7,261.7},{414.6,261.9},
              {{394.9,284.6},{414.3,285.3},1.23,4727},400.3,.76},
              {0x85869a,0x2c2841,0x5f7085,{1.58,.31}},mist);
        scene.add({"skew-cross",Material::stone,0,Relation::planted,"shaded-bed"},
                  {{294,234},{379,302}},[this](const Exposure&){cross();});
        scene.add({"grass-slope",Material::soil,.36},yard,[this](const Exposure&){slope();});
        scene.add({"broken-corner",Material::stone,0,Relation::planted,"grass-slope"},
                  {{184,235},{289,310}},[this](const Exposure&){broken();});
        scene.add({"near-bed",Material::soil,.205},yard,[this](const Exposure&){nearGrass();});
        scene.add({"inscribed-stones",Material::stone,0,Relation::planted,"near-bed"},
                  {{85,243},{348,372}},[this](const Exposure&){stones();});
        scene.add({"foreground",Material::soil,.115},yard,[this](const Exposure&){foreground();});
    }
    void ground(){
        // Mist and lawn share the surveyed horizon. The mist is densest
        // at the low fence, clear of the open sky above the belfry.
        if(!flat){
            haze({109,212},155,37,0xbfd4cf,.39);
            haze({193,219},118,33,0xc9c4cc,.25);
        }
        move(-8,204.5);curve(47,203,96,209,148,216.1);
        curve(191,220.5,222,213,264,221);
        line(494,223);line(496,369);line(-8,369);close();
        if(flat)fill(0x737373);
        else {
            // Let the horizon emerge gradually under the rails. The
            // upper edge of the meadow must not cut a straight band.
            cairo_new_path(c);
            cairo_push_group(c);
            cairo_rectangle(c,-8,186,507,183);
            paintSurface(c,[](double x,double y){
                double ridge=1.9*std::sin(.039*x)+.65*std::cos(.078*x);
                double v=y-ridge-.044*(x-125);
                double patch=std::sin(.134*x-.31*y)+.63*std::sin(.263*x+.29*y)
                    +.43*std::sin(.669*x+.19*y)+.6*std::cos(.097*x+.72*y);
                auto lawn=Pigment(0x514460).toward(0x737891,range(v,194,224))
                    .toward(0x435773,range(v,222,267)).toward(0x222540,range(v,258,353));
                return lawn.toward(0xa0bbbb,.46*bell(x,127,146)*bell(v,231,28))
                    .toward(0x89afb9,.21*bell(x,194,91)*bell(v,258,29))
                    .toward(0x80adbb,.48*bell(x,420,136)*bell(y,291,51))
                    .value(patch*2.03);
            });
            cairo_new_path(c);cairo_pop_group_to_source(c);
            Gradient fade(131,197,128,229);
            fade.at(0,0xffffff,0);fade.at(.48,0xffffff,.26);
            fade.at(.83,0xffffff,.92);fade.at(1,0xffffff,1);
            cairo_mask(c,fade.p);
        }
    }
    void swale(){
        if(flat)return;
        // Thin pools of air follow the undulations behind the first row.
        haze({74,231},97,16,0xbab9c9,.22);
        haze({172,226},109,19,0xbdbacc,.23);
        haze({224,241},60,13,0xb6baca,.14);
        // The two ends of the rail meet lighter ground. The crescent at
        // the west leaves the oak rim clear. The last silver patch shows
        // between the spider's legs when it rebounds from the grass.
        haze({52,214},36,21,0xc4d1cc,.42);
        haze({262,224},32,19,0xc7d3c8,.41);
        for(int j=0;j<8;++j){
            grass(907+j*5,139,221+3*j,224,11,3.8,0x414e68,0xb3c5bc,740);
        }
    }

    void clearing(){
        // A single patch of moonlight follows the gentle fall of the bank.
        // The turf breaks the light at the front. Local shadows are cast
        // independently from each foot by the material renderer.
        if(!flat){
            Layer wash(c);
            shift(153,256);rotate(12.4);
            haze({0,0},145,16,0xc2cebe,.4);
            haze({65,1},87,8,0xe2daba,.54);
            haze({111,2},34,6.8,0xc3d9c9,.26);
        }
        if(!flat){
            grass(723,141,253,199,22,3.6,0x758b99,0xc9d5c7,811);
            grass(349,193,265,176,27,4.1,0x627a8d,0xadbcc5,499);
        }
    }
    void obelisk(const playphraseme::depth::Exposure& e,const playphraseme::depth::Air& air){
        using namespace playphraseme::depth;
        const Foot foot{{195.2,240.3},{212.8,241.2},.84,3047};
        Turf turf(c,flat);
        auto cool=e.colour(0x453d5d,air);
        turf.cast(foot,47,{.93,.28},cool,.39);
        turf.contact(foot,cool,.78);
        {
            Layer clipStone(c);
            foot.mask(c,187,6);
            Gradient darkFace(199,202,206,244);
            darkFace.at(0,cool);darkFace.at(.72,e.colour(0x514862,air));
            darkFace.at(1,0x7e8599);
            poly({{195.1,245.8},{197.1,201.5},{204.2,192},{210.4,199.6},{213.1,245.7}});
            wash(darkFace,71);
            Gradient face(204.2,192.8,212,244);
            face.at(0,e.colour(0xcbd2cb,air));face.at(.72,e.colour(0xb4c4c6,air));
            face.at(1,0x97a6ae);
            poly({{204.2,192},{210.4,199.6},{213.1,245.7},{206.6,245.4}});wash(face,169);
            poly({{197.1,201.5},{204.2,192},{204.5,200.3}});fill(tone(e.colour(0xe1d5bf,air),191));
            if(!flat){
                band({204.3,192.6},{205,198},{205.1,211},{205.2,220},.25,.53,.38,0);
                fill(0xffebc9,.69);
                band({207.8,196.9},{211.7,201},{211.4,228},{212.4,235},.14,.44,.29,0);
                fill(0x534667,.54);
            }
        }
        turf.fringe(foot,3.4,0x607388,0xb4bdbc,.87);
    }

    void wallShadow(){
        // The shading continues beneath the masonry and is interrupted
        // by small tufts at the far edge of the worn path.
        Gradient edge(353,242,348,284);
        edge.at(0,0x231f41);edge.at(.6,0x292746);edge.at(1,0x434465);
        auto shadow=[&](){
            move(230,244);curve(284,234,365,245,498,234);line(500,276);
            curve(465,277,431,283,407,282);curve(387,292,342,276,306,269);
            curve(275,259,253,259,230,244);wash(edge,42);
        };
        playphraseme::depth::Distance::layer(c,flat,{213,220},{500,306},1.73,.18,shadow);
        grass(91,368,255,253,17,6,0x292843,0x423958,860);
    }

    void pathShadow(){
        // A single soft band below all three monuments, with openings
        // for the lighter lawn that breaks between their individual feet.
        haze({413,276},88,14.8,0x454e6b,.6);
        grass(851,437,277,120,-4,4.8,0x333957,0x585c7c,488);
        for(int i=0;i<3;++i){
            Layer ray(c);shift(405+31.*i,284.-4.1*i);rotate(12.4);
            haze({33,2},37,5.5,0xc9d9c3,.44);haze({24,-4},39,4.7,0x363654,.38);
        }
    }

    void cross(){
        using namespace playphraseme::depth;
        const Foot foot{{324.8,276.8},{333.5,275.6},.76,4569};
        Turf turf(c,flat);
        turf.cast(foot,26,{1.51,.36},0x22233f,.53);
        turf.contact(foot,0x252641,.76);
        {
            Layer lean(c);foot.mask(c,242,17);
            shift(3.4,1.1);
            poly({{314.1,248.4},{322.5,247.1},{322.6,254},{333.6,251.4},{334.6,257.9},
                  {325.6,260.5},{330.5,279.6},{323.2,280.1},{319.4,262.5},{311.5,265.4},
                  {310,259.3},{317,256.3}});
            Gradient salt(314,249,321,277.1);
            salt.at(0,0xbfc8bf);salt.at(.59,0xafbdc1);salt.at(.86,0xabb9bf);salt.at(1,0x828dac);
            washEdge(salt,166,1.15,tone(0x2d2648,30));
            lineTo({312,259.7},{318,257.6},.7,tone(0xffdeae,199));
        }
        turf.fringe(foot,3.66,0x4e536a,0xa1b4b8,.77);
    }

    void broken(){
        using namespace playphraseme::depth;
        const Foot foot{{205.6,284.2},{232.6,281.9},1.16,4319};
        Turf turf(c,flat);
        turf.cast(foot,28,{1.51,.44},0x303858,.54);
        turf.contact(foot,0x303751,.95);
        {
            Layer buried(c);foot.mask(c,248,7);
            // Keep the fractured right side exposed. Both flanks continue
            // past the uneven ground, where the grass hides the cut edge.
            Gradient face(215,252,221,286);
            face.at(0,0x98a7b6);face.at(.57,0x8c9db3);face.at(.83,0x8b9aae);face.at(1,0x697e97);
            poly({{204.6,254},{230,251.6},{232,265.5},{226,269.4},{231.5,269.2},
                  {233,287},{206,289}});
            wash(face,137);
            Gradient cold(204,253,215,284);
            cold.at(0,0x413857);cold.at(.52,0x2e2b4a);cold.at(.82,0x2b2847);cold.at(1,0x4e5169);
            poly({{204.6,254},{213,253},{215,288},{205,289}});wash(cold,39);
            Gradient fracture(230,252,232,284);
            fracture.at(0,tone(0x292441,39));fracture.at(.56,tone(0x1c1839,27));
            fracture.at(.9,tone(0x4a465f,73),.43);fracture.at(1,tone(0x4a465f,73),0);
            move(204.6,254);line(230,251.6);line(232,265.5);line(226,269.4);
            line(231.5,269.2);line(232.6,284);lineWash(fracture,1.12);
            lineTo({227.2,269.5},{231.1,266},1.45,tone(0x29223d,32));
            band({213.5,254.1},{218,253.5},{226,252.9},{229.5,252.4},.34,.71,.44,.11);
            fill(tone(0xffdfb8,189));
        }
        turf.fringe(foot,5.2,0x434b67,0x8c9ca9,.93);
        if(!flat){
            Layer grazing(c);shift(231.3,283);rotate(14.8);
            haze({7.5,.4},24,5.7,0xd0d7bd,.69);
        }
    }
    void nearGrass(){
        grass(311,216,285,29,-.44,4.6,0x343454,0x64718a,54);
        grass(332,217,285.8,12,-4.5,5.2,0x192340,0x525c72,69);
        grass(279,237,286.1,27,3.3,3.15,0x536176,0xafc2bc,67);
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
            double width=std::min(1.,length*.079);
            band(p,mix(p,q,.32)+Point{.25*width,.04},mix(p,q,.72),q,
                 rng.between(.15,.62)*width,.51*width,.25*width,0,6);
            fill(col,rng.between(.12,.48));
        }
    }
    void slope(){
        for(int j=0;j<3;++j)grass(211+j,409,286+j*5.,166,9,7.2,0x495d82,0x9cc5c9,504);
        Gradient path(285,268,273,329);
        path.at(0,0xc2c4bd);path.at(.42,0x889eaf);path.at(1,0x59779b);
        auto lane=[&](){
            move(221,280);curve(257,284,294,278,335,276);curve(357,282,394,296,440,305);
            curve(369,314,304,298,277,297);close();wash(path,137);
        };
        playphraseme::depth::Distance::layer(c,flat,{210,263},{460,329},2.17,.17,lane);
        grass(77,319,281,198,4,5.6,0x597d94,0xc5d7cc,489);
        grass(75,328,280,44,2.8,5.6,0x4f637e,0x99afbb,163);
        Gradient fall(191,238,180,358);
        fall.at(0,0x6f82a0);fall.at(.43,0x363855);fall.at(1,0x13142c);
        auto turf=[&](){
            move(-6,247);curve(59,245,82,259,111,260);curve(139,262,143,265,157,266);
            curve(179,266,192,272,211,280);curve(246,284,252,293,284,297);
            curve(324,306,392,314,463,326);curve(481,330,493,330,497,327);
            line(497,370);line(-6,373);close();wash(fall,58);
        };
        playphraseme::depth::Distance::layer(c,flat,{-6,221},{496,370},2.46,.14,turf);
        haze({91,265},87,68,0xa3c2be,.57);
        haze({385,325},151,43,0x88c6be,.5);
        haze({387,297},157,35,0x9cc3c8,.51);
        haze({235,284},82,17,0x435473,.36);
        haze({398,342},120,70,0x6e92ac,.69);
        for(unsigned j=0;j<5;++j){
            grass(107+j,134,270+8*j,205,13,12,0x2d3660,0x94a9b9,601);
            grass(451+j,369,290+9*j,268,29,10,0x465379,0x95b3b9,825);
        }
        for(int j=0;j<4;++j){
            grass(52+j,116,255+3.1*j,140,21,6.1,0x40465d,0x91a8ae,430);
            grass(68+j,192,274+2.1*j,127,29,6.7,0x384359,0x9fb5bd,450);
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
    }
    void foreground(){
        // The dark ridge conceals both carved bases. A broad brush of
        // shade underneath it keeps the fine strokes rooted in the same soil.
        move(39,324);curve(90,295,94,363,175,331);curve(204,295,277,295,301,322);
        curve(327,340,358,347,374,354);
        line(412,368);line(-6,374);close();
        Gradient shade(210,301,208,367);
        shade.at(0,0x15142b,.78);shade.at(.51,0x121326,.94);shade.at(1,0x100e24);
        wash(shade,21);
        if(!flat){
            haze({151,340},74,17,0x101029,.88);
            haze({303,334},85,23,0x11112c,.63);
        }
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
        for(int j=0;j<4;++j){
            grass(815+j,144,339+3.8*j,107,-18,11.7,0x0b0b20,0x2e2a47,425);
            grass(1066+j,319,328+3.2*j,98,34,10.4,0x0e1025,0x272940,436);
        }
        poly({{437,362},{487,339},{497,341},{500,369}});fillEdge(tone(0x818b9d,139),1.3,dark());
        lineTo({445,358},{464,362},1,dark());
    }
    void oak(){Oak(c,flat).draw();}
};
} // namespace midnight
