#pragma once
#include "impacts.hpp"
#include "movement.hpp"
#include "reply.hpp"
#include "trails.hpp"

namespace answer {
struct Performance: Brush {
    const cats::Style& style;
    const Action& action;
    Performance(cairo_t* ctx,const cats::Style& look,const Action& at):
        Brush(ctx),style(look),action(at){}

    void surface(const Movement& pose,Material m,Color color) {
        Layer layer(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        for(const Curve& path:pose.from.curves)if(path.paint==m){
            // On the dark post the tail's negative breaks below the
            // bend. Use the continuous terminal curve drawn with it.
            if(m==Fur && pose.from.key==2095 &&
               std::all_of(path.knots.begin(),path.knots.end(),[](Point p){
                   return p.x>410 && p.y>201;
               }))continue;
            path.trace(*this,[&](Point p){return pose.part(p,m);});
        }
        if(m==Lids && action.f<=1853){
            this->color(color);cairo_fill_preserve(c);
            stroke(.21,color);
        }else if(m==Teeth){
            // The passing spray leaves a dim line at the first wipe
            // and shades the lip marks on either side of drawing 2106.
            if(!pose.right){
                if(pose.from.key==2015)color=0xb29d88;
                if(pose.from.key==2104)color=0xb49f86;
                if(pose.from.key==2105)color=0x645364;
                if(pose.from.key==2107)color=0x76616a;
            }
            this->color(color);cairo_fill_preserve(c);
            stroke(.31,color);
        }else fill(color);
    }
    void shadow(bool right) {
        if(style.flat)return;
        Point spot=right?Point{364,205}:Point{111,205};
        halo(spot,39,4.5,0x221632,.69);
    }
    // The tip lags the paw by a beat. The outside bend is further
    // down in 2109 than on the later return of this same gesture.
    void tailTurn(double f) {
        Point a{83,193};
        Point b=motion(f,{{2108,55,202},{2109,58,210},{2110,59,211},{2111,58,205}});
        Point d=motion(f,{{2108,35,193},{2109,34,207},{2110,32,219},{2111,36,225}});
        Point tip=motion(f,{{2108,17,165},{2109,36,176},{2110,33,193},{2111,23,206}});
        Point p=motion(f,{{2108,32,166},{2109,29,199},{2110,24,212},{2111,19,223}});
        Point q=motion(f,{{2108,25,166},{2109,41,186},{2110,19,198},{2111,20,204}});
        Point tangent=(d-a)*.19;
        band(a,mix(a,b,.54),b-tangent,b,6.25,5.5,5.3,5.4);fill(0xffffff);
        round(b,5.38,0xffffff);
        band(b,b+tangent,d-(p-d)*.53,d,5.4,5.25,5.15,5.38);fill(0xffffff);
        round(d,5.35,0xffffff);
        band(d,p,q,tip,5.38,5.65,6.3,5.76);fill(0xffffff);
        round(tip,5.77,0xffffff);
    }
    // The hedge behind the tail has almost the same density. Follow the
    // exposed upper arc from the haunch, then the tip as it foreshortens.
    // The increasing length on each release belongs to this cat alone.
    void hedge(const Movement& pose){
        if(!pose.right || pose.start<1869 || pose.start>1916)return;
        auto root=[](int f){
            return motion(f,{{1869,375,147},{1870,372,151},{1875,371,148},
                {1876,371,143},{1877,374,142},{1878,377,141},{1883,375,142},
                {1884,372,145},{1885,371,147},{1886,365,149},{1891,367,148},
                {1892,373,149},{1893,375,150},{1894,372,149},{1899,373,147},
                {1900,367,150},{1901,366,152},{1902,358,149},{1907,365,150},
                {1908,368,150},{1909,371,150},{1910,373,149},{1915,370,150},
                {1916,366,151}});
        };
        auto tip=[](int f){
            return motion(f,{{1869,406,181},{1870,396,171},{1875,403,173},
                {1876,412,176},{1877,429,177},{1878,430,177},{1883,423,174},
                {1884,410,169},{1885,398,164},{1886,383,159},{1891,395,165},
                {1892,404,167},{1893,415,170},{1894,424,171},{1899,415,171},
                {1900,397,166},{1901,386,162},{1902,371,159},{1907,383,159},
                {1908,390,161},{1909,403,165},{1910,413,165},{1915,398,162},
                {1916,381,157}});
        };
        Point a=root(pose.from.key);
        Point b=tip(pose.from.key);
        Point axis=b-a;
        double bend=range(axis.x,16.,58.);
        Point u=pose.part(a,Fur), v=pose.part(b,Fur);
        band(u,mix(u,v,.36)+Point{0,1.6*bend},mix(u,v,.66)+Point{0,2.4*bend},
             v,4.55,4.1,5.6,4.77);
        fill(0xffffff);
        round(v,4.76,0xffffff);
        if(pose.from.key==1894 || pose.from.key==1876)
            round(pose.part({371.,152.},Fur),4.,0xffffff);
    }


    void pastRail(const Movement& pose){
        // The post continues behind the curl. Follow the centre of the
        // dark core on the two exposed sides of the crossing.
        auto root=[](int f){return motion(f,{{1850,412,176},{1854,409,176},
            {1856,404,173},{1858,399,163}});};
        auto first=[](int f){return motion(f,{{1850,414,204},{1854,413,196},
            {1856,407,194},{1858,401,183}});};
        auto last=[](int f){return motion(f,{{1850,416,224},{1854,423,217},
            {1856,426,210},{1858,429,194}});};
        auto end=[](int f){return motion(f,{{1850,455,226},{1854,455,218},
            {1856,455,208},{1858,447,191}});};
        auto sample=[&](auto channel){
            const int from=pose.from.key,to=pose.to.key;
            Point a=channel(from);
            if(to>1858)return a;
            return mix(a,channel(to),pose.progress);
        };
        Point point=sample(end);
        band(sample(root),sample(first),sample(last),point,5.3,4.7,6.3,6.12,35);
        fill(0xffffff);
        round(point,6.08,0xffffff);
    }


    void stiffTail(const Movement& pose) {
        // Only the low return of the tail bristles in front of the two
        // taller, motionless stems. The exposed end meets the left trunk.
        if(pose.from.key==1850){
            move(80.,125.);
            curve(77,122,76,119,75,114);line(73.7,118);
            line(68,111);line(66,110);line(63.7,106);
            curve(58,103,53,93,50,94);line(48.,91);
            curve(42,90,38,80,28,77);
            curve(22,73,18,70,15,75);
            curve(11,81,17,85,25,89);
            line(30,90);line(37,98);
            line(32.2,97.4);line(40.1,101.8);
            line(33,100.4);line(42,104.4);
            line(38.8,104.5);line(44.2,107.7);
            line(42.4,108.3);line(34.4,108.9);line(44.6,109.7);line(49,111.2);
            curve(52,114,56,118,58.4,120.1);
            line(53,119.5);line(61.3,121.6);
            line(55.9,123.7);line(64,123.4);
            line(60,126.8);line(66.5,125);
            line(67.5,128.3);line(70.4,128.8);
            line(73.3,139.8);line(75,143.4);line(82,140.1);close();fill(0xffffff);
            // Two fine lines leave the edge without merging into the leg.
            lineTo({46.7,114.1},{50.1,116.4},.82,0xffffff);
            lineTo({50.2,118.5},{53.3,119.7},.64,0xffffff);
        }else{
            move(81,128.5);curve(72,130,68,126,63,124);
            line(59,118);line(58,121);line(52,111);
            line(49,112);line(40,101);line(39,105);
            line(33,94);line(30,87);line(29,92);
            curve(23,85,20,80,12,78);
            curve(5,76,1,82,7,87);
            line(25,103);line(18,102);line(30,108);
            line(24,106);line(36,114);line(30,112);line(43,120);
            line(35,118);line(49,126);line(44,126);line(55,131);
            line(48,132);line(62,134);
            curve(68,138,71,139,81,140);close();fill(0xffffff);
        }
    }


    void coatLight(Gradient& fur,bool right) const {
        // In the scan the raised tail and the body differ by only a
        // few luma levels. Let the narrow rim take the incident light
        // without lifting the whole limb against the disc.
        Color low=right?0x0e0c24:0x0c0b22;
        fur.at(0,style.flat?low:(right?0x151329:0x141328));
        fur.at(.38,style.flat?low:0x100f26);
        fur.at(.78,low);
        fur.at(1,style.flat?low:0x0d0c24);
    }

    void stretch(const Movement& left,const Movement& right){
        // Once the fist closes, illuminate both sides of the thin pull in
        // one group. A layer edge across the nose would catch a second rim.
        shadow(false);shadow(true);
        Layer layer(c);
        cairo_rectangle(c,0.,35.,488.,232.);clip();
        Gradient fur(132,74,140,210);
        coatLight(fur,false);
        silhouette([&]{
            surface(left,Fur,0xffffff);
            surface(right,Fur,0xffffff);
            hedge(right);
            Point p=left.part(left.from.join,Fur),q=right.part(right.from.join,Fur);
            if(std::hypot(p.x-q.x,p.y-q.y)>7.)
                throw std::runtime_error("The stretched muzzle has separated");
            double w=std::max(1.,std::min(right.from.radius,left.from.radius)-.26);
            lineTo(p+Point{-.8,-.2},q+Point{.8,.2},2.*w,0xffffff);
        },fur,{-.7,.82},0xb9a1c8,style.flat?0.:.22);
        for(auto* pose:{&left,&right}){
            surface(*pose,Lids,0xfff1c5);
            surface(*pose,Teeth,0xffefcc);
        }
    }

    void actor(bool right) {
        if((right && !style.right) || (!right && !style.left))return;
        auto pose=action.at(right);
        const double t=action.f+action.phase;
        // The first turn is eight drawings ahead in the approved cycle.
        // The seated partner is already holding the matching profile.
        if((right && t>=2104.) || (!right && t>=2108.)) {
            if(right && t>2107.){
                // The crossing forearm covers the far eye all the way
                // to the next exposure. Clip that opening during its rise.
                Layer hold(c);
                shift(471.,0);scale(-1,1);
                cairo_rectangle(c,-24,0,236,270);clip();
                cats::Cat wheel(c,style,t+8.,true);
                wheel.shadow();
                Gradient fur(84,wheel.back.y-3,102,204);
                fur.at(0,style.flat?wheel.base:0x2a2241);
                fur.at(.3,style.flat?wheel.base:0x18132e);
                fur.at(.72,wheel.base);fur.at(1,style.flat?wheel.base:0x0d0c24);
                silhouette([&]{
                    if(t>=2108.)tailTurn(t);else wheel.tail();
                    wheel.rearFeet();wheel.torso();wheel.forelegs();wheel.front(false);
                    if(t<2108.){
                        oval(83.,126.,10.5,8.4,-16.);
                        fill(0xffffff);
                    }
                },fur,{.7,.82},0xf5bfb1,style.flat?0.:.87);
                if(t<2108.){
                    cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
                    cairo_rectangle(c,-24,0,236,270);
                    cairo_rectangle(c,76,113,24,19);clip();
                }
                wheel.front(true);
            }else cats::Cat(c,style,right?t+8.:2110.,right).perform();
            return;
        }
        shadow(right);
        Layer layer(c);
        const bool splash=right && action.f>=2092;
        const bool attached=bool(pose.from.split);
        double start=right?(attached?108.:88.):70.;
        if(splash)start=12.;
        const double x=right?355.:100.;
        Gradient fur(x,start,x+16.,207);
        coatLight(fur,right);
        cairo_rectangle(c,right?(attached || action.f<1972?0.:splash?100.:212.):0.,
                         0,right?488.:303.,splash?360.:269.);
        clip();
        silhouette([&]{
            bool rail=right && pose.from.key<=1858;
            bool tail=!right && pose.from.key<=1854;
            {
                Layer keep(c);
                if(rail || tail){
                    cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
                    cairo_rectangle(c,-2,-2,492,364);
                    if(rail){
                        double x=pose.from.key<=1854?406:402;
                        cairo_rectangle(c,x,pose.from.key<1858?185:176,78,78);
                    }else cairo_rectangle(c,0,56,75,86);
                    clip();
                }
                surface(pose,Fur,0xffffff);
            }
            if(rail)pastRail(pose);
            if(tail)stiffTail(pose);
            hedge(pose);
            if(right && pose.from.key==2095){
                // Low contrast over the post hides the connection between
                // the bend and its descending end. Carry the visible
                // width at the bend down to the round tip.
                band({414,193},{425,190},{420,208},{421,224},
                     6.3,6.8,6.0,5.9);fill(0xffffff);
                round({421,224},5.9,0xffffff);
            }
            if(right && pose.from.key==2096){
                band({435,188},{436,195},{427,201},{421,204},
                     5.2,5.7,5.8,5.4);fill(0xffffff);
                round({421,204},5.4,0xffffff);
            }
        },fur,{style.fromRight()?-.7:.7,.82},right?0xd5a99d:0xaaa0d0,
          style.flat?0.:splash?.17:.22);
        surface(pose,Lids,0xfff1c5);
        surface(pose,Teeth,0xffefcc);
    }

    void shakenWater(int f,double u){
        // These narrow streaks cross the bright stone. Their black
        // boundaries remain visible all the way through the light.
        auto thrown=[&](Point start,Point end,double width){
            Point delta{6.2*u,10.*u+2.*u*u};
            start=start+delta;end=end+delta;
            const Point p=mix(start,end,.38)+Point{1.4,-1.7};
            const Point q=mix(start,end,.72)+Point{.7,-.8};
            band(start,p,q,end,.19,width,width*.92,.53);
            fillEdge(0xcce0dc,.89,cats::pen);
        };
        if(f==2030){
            thrown({233,183},{239,201},1.38);
            thrown({238,180},{251,202},1.82);
            thrown({238,183},{247,203},1.23);
            thrown({244,185},{253,209},1.46);
            thrown({248,187},{266,207},1.76);
            thrown({249,183},{256,193},1.3);
        }else if(f==2031){
            thrown({230,175},{243,192},1.28);
            thrown({236,180},{249,193},1.55);
            thrown({244,183},{252,192},1.38);
            thrown({239,190},{249,204},1.42);
            thrown({248,189},{254,202},1.31);
            thrown({258,193},{265,204},1.61);
        }else if(f==2032){
            thrown({237,181},{254,202},1.62);
            thrown({242,192},{251,204},1.33);
            thrown({248,191},{257,205},1.41);
            thrown({266,193},{271,202},1.54);
        }else if(f==2033){
            thrown({247,187},{251,197},1.44);
            thrown({250,195},{254,205},1.17);
        }
    }

    void acrossLid(int f,double u) {
        // The water crosses the eye in front of both the white and
        // the dark lid. Its downstream end is rounder than its tip.
        auto streak=[&](Point a,Point b,double width,Point travel) {
            a=a+travel*u;b=b+travel*u;
            Point rise{-.21,-.49};
            band(a,mix(a,b,.28)+rise,mix(a,b,.71)+rise,b,
                 width*.55,width*1.28,width*.99,width*.28);
            color(cats::pen);
            cairo_set_line_width(c,1.96);cairo_stroke_preserve(c);
            Gradient pearl(a.x,a.y-2.,a.x,a.y+1.9);
            pearl.at(0.,0xfff2c9);pearl.at(1.,0xaedee1);
            if(style.flat)fill(0xfff0c5);else fill(pearl);
        };
        if(f==2000){
            streak({172.4,138.9},{184.3,136.6},1.18,{-13.,4.});
            streak({178.5,156.3},{186.4,153.9},1.64,{-12.8,4.9});
        }else if(f==2001){
            streak({175.5,146.5},{183.9,143.5},1.51,{-11.7,3.6});
            streak({184.6,156.0},{193.5,153.7},1.55,{-11.5,-1.5});
        }else if(f==2002){
            streak({175.6,143.9},{187.5,140.8},1.29,{-8.5,1.2});
            streak({171.8,152.5},{184.4,147.5},1.72,{-10.8,4.2});
            streak({170.3,158.8},{179.4,154.3},1.15,{-12.8,7.7});
        }
    }

    void spray() {
        // A bead keeps its axis as it drops over the stone. The second
        // smaller shower is thrown down and to the right by the wrist.
        const double u=action.phase;
        const int f=action.f;
        const bool thrown=f>=2029;
        if(thrown)shakenWater(f,u);
        if(f>=2000 && f<=2002)acrossLid(f,u);
        for(const auto& path:action.drawings.at(f).effects)if(path.paint==Water){
            Point centre{};
            for(Point p:path.knots)centre=centre+p;
            centre=centre*(1./path.knots.size());
            if(thrown && centre.x<230 && centre.y<196)continue;
            if(f==2032 && centre.x<235 && centre.y<196)continue;
            if(f==2031 && centre.y<196 && centre.x<255)continue;
            const double dx=thrown?7.+4.*range(centre.x,230.,302.):
                -13.+5.*range(centre.y,175.,295.);
            const double dy=thrown?11.+12.*range(centre.x,220.,285.):
                -6.5+12.*range(281.-centre.x,0.,165.)+15.*range(centre.y,123.,269.);
            Point travel{dx*u,dy*u+1.42*u*u};
            path.trace(*this,[&](Point p){return p+travel;});
            Gradient pearl(centre.x,centre.y+travel.y-2.,centre.x,centre.y+travel.y+2.);
            pearl.at(0,0xfff2c9);pearl.at(1,0xaedee1);
            // Ink belongs outside the bright core, even where a falling
            // streak narrows to a single white sample.
            color(cats::pen);
            cairo_set_line_width(c,2.10);cairo_stroke_preserve(c);
            if(style.flat)fill(0xfff0c5);else fill(pearl);
        }
    }

    void wash() {
        const int f=action.f;
        const double u=action.phase;
        Layer layer(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        for(const auto& path:action.drawings.at(f).effects)if(path.paint==Ink){
            if(f>=2106 && std::all_of(path.knots.begin(),path.knots.end(),[](Point p){
                return p.y>217 && p.x<178;
            }))continue;
            path.trace(*this,[&](Point p){
                // The centre clears first. Outside the ring the thrown
                // edges are already moving down past the stones.
                Point r=p-Point{374.,122.};
                double length=std::max(44.,std::hypot(r.x,r.y));
                return p+r*((22.+10.*range(f,2104,2108))*u/length)+Point{0,4.*u};
            });
        }
        Gradient ink(310,55,332,287);
        ink.at(0,0x16102d);ink.at(.57,0x0e0b26);ink.at(1,0x0a0920);
        if(style.flat)fill(0x0e0b26);else fill(ink);
    }

    void play(){
        const auto left=action.at(false),right=action.at(true);
        if(style.left && style.right && left.from.split && right.from.split)
            stretch(left,right);
        else {actor(false);actor(true);}
        double f=action.f+action.phase;
        // The repeated twig skips one position at the bristling pose.
        const double wind=f-1.+range(f,1988.,1989.);
        cats::Cemetery(c,style).twig(wind);
        Impacts(c,f).paint();
        if(action.f>=1994 && action.f<=2039)spray();
        Reply(c).draw(f);
        if(action.f==2103){
            // A last flying mark crosses the aperture for this single
            // drawing. Its leading end descends toward the cheek.
            const Point eye=left.part(left.from.eye,Lids);
            const double travel=left.from.eye.x-eye.x+3.0*action.phase;
            band({155.-travel,119},{152.-travel,120},{150.-travel,125},
                 {146.-travel,130},1.1,2.8,3.1,1.6);
            fill(0x100d29);
        }
        if(action.f>=2104)wash();
        Trails(c).run(f);
    }
};
} // namespace answer

namespace assignment {
class Player {
    const cats::Style style;
    answer::Drawings drawings;
    playphraseme::Sheet set,frame;
public:
    explicit Player(int height,cats::Style s={}):
        style(s),set(height*61/45,height),frame(height*61/45,height) {
        double zoom=height/360.;
        for(auto* c:{set.ctx,frame.ctx})cairo_scale(c,zoom,zoom);
        cats::Cemetery(set.ctx,style).background();
        if(!style.flat){
            // The back bevel is seen in reflected sky light. A second
            // black line here reads as an extra claw beside the wrist.
            playphraseme::Brush stone(set.ctx);
            stone.lineTo({197.,197.5},{275.,199.},1.46,0x51537c,.95);
            cats::paper(set);
        }
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        if(cue.drawing<1850 || cue.drawing>=2110)
            throw std::out_of_range("Outside w08");
        frame.copy(set);
        answer::Action action{drawings,cue.drawing,cue.phase()};
        answer::Performance(frame.ctx,style,action).play();
        frame.check();
        return frame;
    }
};
} // namespace assignment
