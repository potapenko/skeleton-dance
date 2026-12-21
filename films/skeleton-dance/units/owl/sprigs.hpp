#pragma once
#include "gaze.hpp"

namespace owl {
// Free ends are exposed on ones once the pullback finishes. The two tips
// above the disc reverse at different times, the stem bends between them.
// The cropped lower split passes the fixed prongs without pulling them.
struct Sprigs: Brush {
    Color ink;
    double t;
    Sprigs(cairo_t* ctx,Color pigment,double f):Brush(ctx),ink(pigment),t(f){}

    // The first pair holds the same drawing. Phase seven first appears
    // on the following sweep. Keep the derivative at the wrap and limit
    // each coordinate at its own extremum.
    double channelAt(const double (&v)[8])const{
        int i=static_cast<int>(t)%8;
        double u=t-std::floor(t);
        if(t<560.){
            if(t<=559.)return v[6];
            return lerp(v[6],v[0],ease(u));
        }
        double a=v[(i+7)%8],b=v[i],c=v[(i+1)%8],d=v[(i+2)%8];
        double l=tangent({-1,a},{0,b},{1,c}),r=tangent({0,b},{1,c},{2,d});
        return lerp(b,c,ease(u))+u*(1.-u)*((1.-u)*l-u*r);
    }
    Point sway(const Point (&v)[8])const {
        double x[8],y[8];
        for(int i=0;i<8;++i){x[i]=v[i].x;y[i]=v[i].y;}
        return {channelAt(x),channelAt(y)};
    }
    void bud(Point p,double rx,double ry,double angle){
        Layer keep(c);
        shift(p.x,p.y);rotate(angle);scale(rx,ry);
        move(-1.18,-.08);curve(-.55,-.66,-.32,-1.,.16,-1.);
        curve(.74,-1.,1.,-.48,1.,.19);
        curve(.97,.92,.49,1.06,-.06,.96);
        curve(-.56,.83,-.85,.35,-1.18,-.08);close();fill(ink);
    }
    void overhead(){
        double reveal=range(t,556.,558.);
        auto landing=[&](Point from,Point to){return mix(from,to,reveal);};
        Point fork=landing(motion(t,{{548,236,-60},{550,238,-44},{552,240,-21},
                                     {554,246,-1},{556,252,18}}),
            sway({{230,23},{233,25},{236,33},{239,38},{231,39},{232,38},{232,24},{230,20}}));
        Point stem=landing({161,-12},
            sway({{140,-7},{147,-6},{158,-5},{171,-5},{174,-5},{165,-5},{119,-6},{133,-5}}));
        Point knee=landing(motion(t,{{550,169,-48},{552,168,-25},{554,198,-3},{556,211,17}}),
            sway({{170,20},{185,26},{191,22},{196,23},{202,16},{206,12},{171,5},{165,14}}));
        Point shoulder=landing(knee-Point{15,6},
            sway({{156,16},{176,22},{180,16},{184,14},{193,9},{194,4},{142,6},{148,12}}));
        Point bend=landing(knee+Point{14,1},
            sway({{187,23},{201,30},{212,32},{217,35},{212,26},{217,20},{200,4},{193,17}}));
        Point joint=landing(fork-Point{12,0},
            sway({{218,23},{220,29},{226,34},{229,39},{222,36},{225,31},{214,9},{215,14}}));
        m(stem);b(mix(stem,shoulder,.4),shoulder,knee);
        b(bend,joint,fork);stroke(1.64,ink);

        Point high=landing(motion(t,{{548,323,-31},{550,318,-22},{552,312,-3},
                                     {554,312,15},{556,313,34}}),
            sway({{305,45},{306,43.5},{307,38},{309,32.5},{306,29},{306,36},
                  {307,42},{308,48}}));
        Point low=landing(motion(t,{{548,314,-19},{550,310,-4},{552,309,16},
                                    {554,309,36},{556,306,48}}),
            sway({{301,58},{302,56},{301.5,53},{308,48},{308,40},{306,50},
                  {305,56},{303,60.5}}));
        Point highA=landing(fork+Point{15,1},
            sway({{255,27},{255,23},{263,30},{269,29},{248,48},{255,49},{251,41},{261,31}}));
        Point highB=landing(high-Point{28,11},
            sway({{280,35},{286,32},{280,19},{294,19},{284,22},{285,28},{277,44},{281,53}}));
        Point lowA=landing(fork+Point{16,13},
            sway({{256,31},{265,25},{263,32},{266,35},{255,51},{256,53},{248,46},{262,32}}));
        Point lowB=landing(low-Point{17,9},
            sway({{281,54},{284,48},{285,44},{293,34},{290,32},{282,51},{280,57},{265,65}}));
        m(fork);b(highA,highB,high);stroke(1.27,ink);
        m(fork);b(lowA,lowB,low);stroke(1.42,ink);
        bud(high,channelAt({9.3,9.5,10,8.7,8.5,11,10,11.8}),
            channelAt({3.8,4,5.1,4.7,3.5,4.6,4.1,4.5}),
            lerp(12.,channelAt({6,17,28,36,13,12,-9,-12}),reveal));
        bud(low,channelAt({11,10,11.4,9.6,10,10.7,10.8,12}),
            channelAt({4,4.5,4.9,5,4.4,5.3,4.5,5.2}),
            lerp(24.,channelAt({15,23,30,28,24,0,9,-4}),reveal));

        // The short left stem has its own attachment near the frame edge.
        if(t<=556.)return;
        Point small=landing({146,-17},
            sway({{155,22},{158,19},{162,15},{165,8},{172,15},{163,17},{149,23},{150,20}}));
        Point start=sway({{136,-5},{143,-5},{148,-5},{154,-6},{149,-6},{128,-6},{118,-6},{125,-6}});
        m(start);b(start+Point{5,9},small-Point{7,5},small);stroke(1.36,ink);
        bud(small,8.8,4.35,channelAt({40,53,55,69,39,26,34,48}));
        Point elbow=landing({244,-16},
            sway({{240,29},{240,30},{243,36},{241,42},{237,46},{234,42},{231,33},{237,26}}));
        lineTo(fork,elbow,1.54,ink);
        bud(elbow,channelAt({9,10.5,8.6,9.5,10,7.4,8,8.8}),4.57,
            channelAt({41,24,18,18,48,68,97,43}));
        Point far=landing({394,-23},
            sway({{386,4},{387,8},{385,10},{384,8},{386,6},{387,2},{383,-1},{385,2}}));
        Point root=sway({{329,-5},{338,-4},{353,-5},{358,-5},{359,-7},{361,-6},{316,-2},{310,-6}});
        Point end=sway({{366,9},{373,10},{371,9},{376,6},{379,4},{374,3},{361,-4},{358,2}});
        m(root);b(root+Point{16,10*reveal},landing({365,-23},end),far);stroke(1.4,ink);
        bud(far,10.3,4.7,channelAt({-15,-7,15,20,18,12,-8,-9}));
        bud(landing({209,-12},sway({{218,0},{221,-1},{228,-1},{222,0},
            {218,-1},{214,-3},{212,-2},{214,0}})),7.6,4.6,15);
        Point fringe=landing({188,-15},sway({{186,-4},{200,-8},{209,-8},{206,-9},
            {195,-8},{187,-4},{196,-3},{183,-4}}));
        bud(fringe,5.2,4.6,8);
    }
    void underfoot(){
        if(t<554.)return;
        Point base=sway({{221,372},{222,372},{222,372},{222,372},
                         {221,372},{218,372},{216,372},{221,372}});
        Point crest=sway({{272,342.6},{277,341.5},{291,340},{275,342},
                          {255,348.7},{253,347.5},{255,346.2},{267,343.4}});
        Point fork=sway({{352,367},{372,371},{358,356},{340,357},
                         {345,346},{349,355},{337,364},{337,368}});
        Point elbow=sway({{314,355},{347,359},{337,348},{314,353},
                          {293,362},{316,372},{312,370},{316,370}});
        Point high=sway({{408,348},{412,348},{415,354},{407,351},
                         {419,354},{408,345},{403,345},{388,341}});
        Point low=sway({{422,359},{425,365},{417,370},{415,362},
                        {409,363},{417,360},{414,357},{418,357}});
        Point rise=sway({{372,363},{396,363},{405,360},{390,345},
                         {383,340},{388,341},{385,335},{372,343}});
        Point dip=sway({{392,365},{411,369},{393,372},{383,349},
                        {384,353},{397,352},{391,348},{397,355}});
        Layer moveIn(c);
        shift(track(t,{{554,30.},{556,17.},{558,0.}}),track(t,{{554,36.},{556,12.},{558,0.}}));
        band(base,base+Point{11,-18},crest-Point{25,0},crest,4.,3.2,1.1,.92);fill(ink);
        Point lead=crest+Point{channelAt({23,28,26,26,25,21,17,18}),0};
        Point sweep=sway({{335,366},{358,371},{353,354},{330,357},
                          {336,347},{341,358},{329,369},{330,368}});
        Point highRoot=sway({{368,365},{378,373},{377,359},{364,354},
                             {358,338},{368,342},{371,339},{355,362}});
        m(crest);b(lead,elbow,sweep);b(mix(sweep,fork,.33),mix(sweep,fork,.67),fork);
        b(highRoot,rise,high);stroke(1.84,ink);
        Point lowRoot=sway({{380,369},{399,370},{378,364},{368,358},
                            {369,350},{368,354},{364,354},{366,361}});
        m(fork);b(lowRoot,dip,low);stroke(1.52,ink);
        bud(low,10.7,5.2,channelAt({-11,-6,10,7,4,-3,-4,-8}));
    }
};
} // namespace owl
