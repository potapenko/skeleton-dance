#pragma once
#include "plate.hpp"

namespace panorama {
// One set for the entire 459-drawing pan. All paths use world coordinates.
struct Lawn : Brush {
    const Set& world;
    static constexpr double period=1973;
    Lawn(cairo_t* ctx,const Set& set):Brush(ctx),world(set) {}

    void bandPaths(int index,double left) {
        auto& paths=world.outlines[index];
        for(size_t j=0;j<paths.size();j++) {
            auto [l,r]=world.extents[index][j];
            if (r<left-3 || l>left+491) continue;
            const auto& path=paths[j];
            size_t n=path.size();
            m(mix(path.back(),path.front(),.5));
            for(size_t k=0;k<n;k++) {
                Point p=path[k], q=path[(k+1)%n];
                b(p,p,mix(p,q,.5));
            }
            close();
        }
    }
    void paintBand(int index,Color col,double strength,double left) {
        bandPaths(index,left);
        fill(col,strength);
    }
    void sky() {
        Gradient g(0,-4,0,143);
        g.at(0,0x21183e); g.at(.32,0x412e60);
        g.at(.61,0x604273); g.at(.88,0xa5789d); g.at(1,0x976b96);
        paint(g);
    }
    void grass(double left) {
        auto& horizon=world.outlines[Set::Horizon].front();
        move(-2,horizon.front().y);
        for(auto p:horizon) l(p);
        line(period+2,horizon.back().y); line(period+2,366); line(-2,366); close();
        Gradient g(0,102,0,373);
        g.at(0,0x685583); g.at(.19,0x4d4d77); g.at(.38,0x46577c);
        g.at(.61,0x3d5674); g.at(.86,0x304261); g.at(1,0x171631);
        fill(g);
        halo({395,211},370,132,0x76c0c1,.31);
        halo({1015,205},245,109,0x7aa5c0,.24);
        halo({1405,269},266,100,0x83b5b3,.22);
        halo({1610,181},184,153,0x35234a,.35);
        paintBand(Set::Shadow,0x211c42,.26,left);
        paintBand(Set::Pool,0x8bc7b7,.10,left);
        paintBand(Set::Leaves,0x16233d,.20,left);
        paintBand(Set::Tips,0x94cbbe,.115,left);
        paintBand(Set::Blades,0x0e1939,.24,left);
        paintBand(Set::Glints,0x84bbbb,.135,left);
        Gradient mist(0,103,0,219);
        mist.at(0,0xc296ba,.02);mist.at(.36,0xd9abc3,.15);mist.at(1,0x7ba9b0,0);
        cairo_rectangle(c,-1,105,period+2,117);fill(mist);
        Gradient apron(0,283,0,370);
        apron.at(0,0x121630,0);apron.at(.76,0x171a32,.35);apron.at(1,0x101327,.85);
        cairo_rectangle(c,-1,282,period+2,96);fill(apron);
    }
    void slab(Point a, Point b, Point c1, Point d, Point side, Color face, Color flank) {
        Gradient f(a.x,a.y,d.x,d.y);
        f.at(0,face); f.at(.54,blend(face,0x453761,.16));
        f.at(1,blend(face,0x2c3452,.69));
        if (side.x<0) poly({a+side,a,d,d+side});
        else poly({b,b+side,c1+side,c1});
        fill(flank);
        poly({a,b,c1,d});fillEdge(f,.74,0x272044);
        lineTo(a,b,1.24,0xffdebd,.47);
        lineTo(a,a+side,.85,0xffdfbd,.27);
        halo(mix(c1,d,.5),length(d-c1)*1.06,12,0x161833,.85);
    }
    void stones(double left) {
        if(left<615 && left+488>18) {
            slab({44,133},{64,132},{64,161},{43,163},{-5,0},0xb3a3a7,0x292446);
            slab({113,111},{131,111},{131,149},{114,149},{-11,1},0x94849c,0x1f1939);
            slab({217,108},{235,110},{231,139},{210,142},{-9,2},0xb7a0af,0x3f3658);
            // The obelisk has a raised foot and a chipped, narrow shoulder.
            poly({{279,150},{287,82},{295,72},{305,74},{314,149}});
            Gradient monument(279,89,310,153);
            monument.at(0,0xb29caf);monument.at(1,0x655277);fill(monument);
            poly({{295,72},{306,74},{311,81},{319,142},{327,154},
                  {319,159},{307,149},{303,86},{301,77}});fill(0xccb2ac);
            lineTo({282,148},{305,149},1.3,0x3b315b);
            slab({363,115},{420,116},{419,173},{364,180},{-4,4},0xaa96a6,0x524268);
            move(364,134);curve(371,143,370,148,382,149);
            curve(389,155,398,148,406,154);stroke(1.15,0x453753,.84);
            slab({474,115},{510,118},{494,168},{458,168},{-13,-3},0x938298,0x282242);
            poly({{455,168},{497,167},{500,178},{451,180}});fill(0x64567a);
            slab({548,134},{561,133},{565,160},{552,163},{-9,1},0xa694a3,0x37294e);
            slab({606,115},{617,116},{618,142},{605,143},{-5,-1},0x84718e,0x372c4d);
        }
        if(left<1100 && left+488>575) {
            poly({{613,201},{629,150},{641,150},{622,205}});fill(0x322748);
            poly({{623,206},{640,150},{667,148},{669,161},{652,178},
                  {663,176},{659,196},{648,202}});
            Gradient broken(648,150,640,211);
            broken.at(0,0xb5a2af);broken.at(.77,0x867992);broken.at(1,0x534771);
            fill(broken);
            lineTo({637,151},{667,148},1.4,0xfbdcbd,.58);
            slab({705,126},{719,136},{708,171},{688,164},{9,1},0x242044,0xa994a5);
            slab({749,104},{760,105},{764,123},{751,124},{-6,-1},0x85758f,0x332846);
            slab({826,101},{848,99},{853,121},{829,122},{-6,2},0xb4a4b0,0x48365c);
            // Foreshortened stone with a pale bevel, a recessed tablet and a dark base.
            poly({{880,101},{894,95},{935,95},{955,139},{944,145},{924,102}});
            fill(0xb5a4af);
            poly({{880,101},{923,101},{945,145},{900,146}});fill(0x282543);
            poly({{889,108},{916,107},{928,132},{899,132}});fill(0x353051);
            poly({{899,146},{945,145},{948,164},{906,155}});fill(0x312747);
            poly({{945,145},{956,139},{957,159},{948,164}});fill(0x9a859d);
            lineTo({885,101},{924,101},1.23,0xf2d1bd,.61);
            slab({1021,97},{1074,97},{1074,153},{1021,158},{3,2},0x2b2546,0x201a3c);
        }
        if(left<1550 && left+488>1080) {
            poly({{1126,105},{1140,99},{1140,135},{1130,165},{1113,165},{1128,132}});
            fill(0x100f2d);
            slab({1140,99},{1174,98},{1175,133},{1141,134},{3,3},0x93839b,0x38274c);
            poly({{1141,134},{1175,133},{1170,153},{1130,166}});fill(0x383152);
            halo({1173,166},76,23,0x15122d,.89);
            slab({1330,148},{1349,143},{1353,166},{1335,175},{-8,-2},0xaca1ad,0x26213a);
            slab({1483,131},{1504,128},{1506,150},{1484,162},{-8,0},0x8e7892,0x201a39);
            slab({1530,120},{1546,117},{1546,137},{1530,140},{-9,1},0x866e87,0x2b213c);
        }
        if(left+488>1547) {
            slab({1581,114},{1595,110},{1608,135},{1590,139},{-6,-3},0xa1919b,0x362747);
            slab({1630,110},{1643,112},{1636,124},{1624,127},{-5,0},0x897c93,0x241c36);
            slab({1682,138},{1699,140},{1693,178},{1675,173},{6,4},0x18142e,0xab98a3);
            move(1800,180);line(1814,138);curve(1820,115,1840,114,1851,124);
            line(1857,139);line(1841,181);close();
            Gradient face(1819,122,1841,179);face.at(0,0x211a37);face.at(1,0x100f29);
            fill(face);
            poly({{1851,124},{1862,127},{1865,138},{1850,179},{1841,182},{1856,138}});
            fill(0x94849c);
            lineTo({1852,124},{1858,125},1.3,0xf0d5c7,.7);
            slab({1880,134},{1891,135},{1894,154},{1882,153},{-9,0},0x918598,0x27203c);
        }
    }
    void fence(double left) {
        if(left+488>1185 && left<1760) {
            const Color chalk=0xcda4af;
            auto rail=[&](Point a,Point b) {
                lineTo(a,b,5.8,0x362445,.8);
                lineTo(a+Point{0,-3},b+Point{0,-3},1.32,chalk,.75);
                lineTo(a+Point{0,4},b+Point{0,4},1.16,chalk,.54);
            };
            rail({1217,127},{1254,111});
            rail({1254,111},{1393,120});
            rail({1414,127},{1559,103});
            rail({1571,100},{1689,113});
            rail({1689,113},{1723,112});
            poly({{1544,122},{1551,92},{1560,92},{1556,105},{1545,119}});
            fill(0x211837);
            poly({{1686,117},{1694,117},{1697,139},{1689,140}});fill(0x28203e);
            lineTo({1694,118},{1697,137},3.8,chalk,.8);
        }
        if(left<620) {
            lineTo({180,90},{223,82},3.1,0xd4b1bd,.76);
            lineTo({177,100},{224,90},2.9,0xe4b5bc,.72);
            lineTo({223,81},{283,108},3.7,0xdeb8c4,.74);
            lineTo({223,90},{270,111},2.9,0xb598b1,.8);
            lineTo({528,117},{576,125},2.,0xd1abbd,.75);
            lineTo({528,126},{576,135},1.8,0xc9abbe,.75);
        }
        paintBand(Set::Rails,0xffd8c5,.44,left);
        for (Point p : {Point{224,85},{534,116},{1254,110},{1418,123},
                        {1582,98},{1723,114.9}}) {
            // The end of the rail has a much smaller catch than the joint.
            // Place the reflected centre on the rail, not in the sky above it.
            if(p.x>1700.) {
                halo(p,13.5,11.,0xffd4b6,.205);
                shine(p.x,p.y,5.85,0xffe8ce,-13,.32);
            } else {
                bool large=p.x<250;
                halo(p,large?34:20,large?32:16,0xffd4b6,.33);
                shine(p.x,p.y,large?19:8,0xffe8ce,16,large?.51:.58);
            }
        }
    }
    void tips(double left) {
        // The finest photographed forks are intermittent in the dark
        // contour groups. Carry their shafts to the last surviving tips.
        auto fork=[&](Point a,Point b0,Point bend,Point z,double w) {
            m(a);b(b0,bend,z);stroke(w,0x18102e,.91);
        };
        if(left+488>1320 && left<1480) {
            fork({1395,93},{1375,66},{1387,51},{1379,21},1.62);
            fork({1385,70},{1378,58},{1375,59},{1375,46},1.09);
            fork({1384,52},{1393,37},{1383,29},{1389,12},.95);
            fork({1407,82},{1407,61},{1396,54},{1399,33},1.34);
            fork({1419,66},{1434,46},{1422,38},{1431,18},1.16);
            fork({1422,60},{1439,56},{1435,50},{1442,44},1.1);
        }
        if(left+488>1580 && left<1750) {
            fork({1693,106},{1658,59},{1666,43},{1655,7},2.64);
            fork({1675,81},{1681,56},{1670,45},{1672,14},1.3);
            fork({1678,80},{1701,66},{1684,55},{1707,18},1.76);
            fork({1669,67},{1663,56},{1648,56},{1645,26},1.21);
            fork({1651,46},{1648,33},{1653,27},{1649,9},.81);
            fork({1683,69},{1710,61},{1713,74},{1723,44},1.02);
            fork({1699,32},{1695,23},{1703,8},{1698,-4},.88);
            fork({1692,51},{1714,39},{1721,41},{1721,12},1.14);
            fork({1666,40},{1683,28},{1672,17},{1679,-4},1.09);
            fork({1623,88},{1623,67},{1637,47},{1631,31},1.14);
        }
        if(left+488>1750 && left<1820) {
            fork({1764,187},{1767,166},{1781,132},{1775,102},1.58);
            fork({1777,188},{1772,154},{1796,126},{1790,85},1.71);
            fork({1781,187},{1777,154},{1801,139},{1803,116},1.24);
            fork({1781,141},{1782,130},{1773,128},{1768,122},1.24);
        }
        if(left<406) {
            fork({158,2},{227,-6},{258,14},{282,-5},2.9);
            fork({277,-3},{319,8},{345,-2},{375,13},1.89);
            fork({322,121},{324,80},{313,61},{313,23},1.56);
            fork({327,95},{360,79},{347,70},{353,51},1.08);
            fork({324,86},{331,61},{326,53},{336,32},1.12);
            fork({324,76},{307,64},{313,59},{303,45},1.02);
        }
        if(left<1020 && left+488>550) {
            fork({590,100},{576,67},{578,27},{563,-3},1.66);
            fork({607,45},{637,20},{623,15},{634,-6},1.49);
            fork({764,102},{781,36},{745,54},{753,-5},1.82);
            fork({770,56},{786,42},{766,32},{776,2},1.12);
            fork({765,44},{750,32},{762,6},{751,-1},1.29);
            fork({953,124},{942,58},{971,45},{967,2},1.9);
            fork({949,82},{926,63},{941,33},{931,12},1.26);
            fork({949,63},{953,19},{944,39},{949,5},1.08);
            fork({953,94},{974,79},{968,70},{977,48},1.17);
        }
    }
    void grove(double left) {
        paintBand(Set::Brushwood,0x392952,.76,left);
        paintBand(Set::Boughs,0x1d1438,.92,left);
        // Dark trunk straddling the splice in the painted roll.
        if(left<140) {
            move(-1,-9);line(12,-9);curve(9,21,24,62,13,72);
            line(-1,83);close();fill(0x211a39);
        }
        if(left>1410) {
            move(1959,-9);curve(1964,23,1950,37,1959,60);
            curve(1949,72,1939,60,1924,53);
            curve(1936,69,1941,73,1954,72);
            curve(1949,92,1918,128,1934,146);
            line(1944,164);line(1965,154);line(1948,136);
            curve(1943,119,1960,104,1973,81);
            line(1974,-9);close();fill(0x211a39);
        }
    }
    void foreground(double left) {
        // Two distinct foreground trees and a narrow middle one. Their
        // streaks follow the bark, with an inset reflected light at the roots.
        // The rail goes *behind* both foreground trunks, including their
        // illuminated faces. The fissures sit on this continuous support.
        if(left<1382 && left+488>1190) {
            move(1237,-9);curve(1244,23,1297,39,1279,83);
            curve(1260,124,1298,146,1276,190);
            line(1299,191);curve(1338,143,1283,131,1299,86);
            curve(1311,48,1278,21,1264,-9);close();fill(0x241937);
        }
        if(left<228) {
            move(139,-9);curve(66,75,173,80,116,148);
            line(145,178);line(170,158);curve(192,87,121,56,178,-9);
            close();fill(0x21182f);
        }
        paintBand(Set::Bark,0x1b1532,.99,left);
        paintBand(Set::Core,0x0b0922,.93,left);
        paintBand(Set::Edge,0x86668b,.49,left);
        if(left+488>1170 && left<1398) {
            move(1286,44);curve(1299,61,1299,73,1290,97);
            curve(1277,136,1323,137,1307,178);
            curve(1289,210,1323,220,1360,225);
            stroke(3.1,0xb3a2bd,.48);
            move(1275,22);curve(1316,49,1290,75,1293,109);
            curve(1297,137,1332,143,1313,180);
            stroke(1.05,0xe0b9b4,.54);
            move(1277,166);curve(1281,186,1265,196,1276,215);
            stroke(1.35,0x86698c,.72);
            move(1287,71);curve(1283,98,1275,107,1297,144);
            curve(1319,183,1267,195,1299,228);
            stroke(3.5,0x120e2b,.73);
            move(1298,190);curve(1288,216,1321,230,1340,232);
            stroke(2.1,0x77adb4,.54);
        }
        if(left<247) {
            move(138,33);curve(117,58,169,64,160,117);
            curve(155,145,146,158,164,188);stroke(3.7,0x544269,.62);
            move(164,61);curve(182,88,171,120,163,139);
            stroke(2.2,0xc3abc3,.61);
            move(122,68);curve(118,12,173,55,164,2);stroke(1.8,0x9d7192,.42);
            move(130,56);curve(130,86,192,118,153,158);
            curve(139,175,165,186,182,196);stroke(4,0x130e29,.81);
        }
        if(left<830 && left+488>690) {
            // Two small exposed objects in the grass. The dark oval is
            // visible before the dancer covers it.
            poly({{726,186},{733,182},{742,186},{741,195},{729,198}});
            fill(0xb3aba8);
            oval(735,190,3.35,3.7,14);fill(0x211933);
            move(763,186);curve(770,170,785,179,787,188);
            curve(780,197,772,188,763,186);fill(0xb5a6a3);
        }
        if(left<1590 && left+488>1515) {
            move(1524,220);curve(1544,226,1550,218,1554,199);
            curve(1555,213,1551,217,1573,209);
            curve(1561,223,1552,227,1524,220);fill(0x191630,.82);
            move(1539,220);curve(1546,213,1545,207,1558,197);
            stroke(1.25,0x17162c,.79);
        }
    }
    void draw(Point pan) {
        sky();
        double left=1350.-pan.x;
        left-=std::floor(left/period)*period;
        for(double u=left;u+488>0;u-=period) {
            Layer local(c);
            shift(-u,pan.y);
            cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
            cairo_rectangle(c,0,-10,period,386);clip();
            cairo_set_antialias(c,CAIRO_ANTIALIAS_DEFAULT);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
            sky();
            grass(u);grove(u);tips(u);fence(u);stones(u);foreground(u);
        }
    }
};
} // namespace panorama
