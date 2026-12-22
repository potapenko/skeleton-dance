#pragma once
#include "motion.hpp"

namespace assignment {
struct Layers {
    bool flat=false, set=true, thrower=true, skull=true, owl=true, feathers=true;
};

struct Cast:Painter {
    static constexpr Color pen=0x0a0820;
    const Layers& show;
    Cast(cairo_t* ctx,const Survey& s,const Layers& layers):
        Painter(ctx,s,layers.flat),show(layers){}
    Color black()const{return tone(pen,0x131313);}
    void enamel(Point light,double span){
        if(flat){fill(0xd3d3d3);return;}
        Gradient ivory(light.x-8,light.y-14,span);
        ivory.at(0,0xfffce3);ivory.at(.27,0xfff0ce);ivory.at(.63,0xe8d0ae);
        ivory.at(1,0xc7b99f);fill(ivory);
    }
    template<class Motion>
    void bones(int k,const Motion& move,Point light,double span){
        pose(k,1,move);
        // Overlap the edge tint with the measured pen. A translucent
        // crack through a socket would otherwise expose the stage.
        fillEdge(black(),.64,black());
        pose(k,0,move);
        // A narrow outside key line keeps the photographed gaps. The
        // jaw, teeth and crown then receive one common field of light.
        color(black());cairo_set_line_width(c,1.64);cairo_stroke_preserve(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        enamel(light,span);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
    }
    // The far socket rolls onto the silhouette on the long held accent.
    // Restore the shared rim before cutting the two distinct wedges into
    // the same field of ivory. These are hand-fitted cubic controls.
    void expression(const Gesture& g) {
        auto M=[&](double x,double y){m(g({x,y}));};
        auto C=[&](double x,double y,double p,double q,double r,double s){
            b(g({x,y}),g({p,q}),g({r,s}));
        };
        auto L=[&](double x,double y){l(g({x,y}));};
        if(g.key==3277) {
            M(157.2,77.8);L(165.9,76.6);L(165.6,85.1);L(158,85.1);
            close();enamel(g.skull,154.);
            M(150.6,100.3);
            C(135.2,96.1,128.5,89.1,128.8,73.1);
            C(128.3,57.7,151.8,37.3,171.6,37.1);
            C(189.3,36.7,202.6,46.8,202.35,60.5);
            C(202.3,68,201.7,75.9,199.5,82.7);
            C(188.1,84.9,174.6,82.1,165.1,85.1);
            L(165.4,77.1);L(155.7,84.4);L(157,96.6);
            C(154.5,96.8,152.7,98.4,150.6,100.3);close();
            color(black());cairo_set_line_width(c,1.82);cairo_stroke_preserve(c);
            enamel(g.skull,154.);
            M(171,54.2);C(173,50,175.2,56.5,182.1,57.2);
            C(187.8,57.3,189.2,59.3,187.1,65.3);
            C(182.7,75.8,178,71,175.9,65.9);
            C(173.9,59.3,169,58,171,54.2);close();
            M(193.4,43.8);C(197.5,46.4,200.9,54.8,199.9,59.6);
            C(199.4,62.7,197.4,65.5,194.9,62.4);
            L(189.35,58.1);C(190.5,53,191.7,46.1,193.4,43.8);close();
            M(190.5,63.6);C(193.7,65.4,195.2,68.2,198.3,70.8);
            C(199.4,73.1,193.6,74,188.6,75.1);
            C(189.3,71.3,189.4,66.7,190.5,63.6);close();fill(black());
            M(161.3,61.4);C(160.2,68.7,165.4,68,165.5,70.1);
            C(164,72.5,157.1,70.7,154.4,74.4);
            M(145.2,87.4);C(154.7,86.6,161.5,78.4,169.5,75.6);
            M(165.7,77.9);C(163.7,83,166,94,166.3,98.5);
            M(156,84);C(155.1,91,156.7,96,158.2,103.4);
            stroke(1.36,black());
            M(169,81);L(169.4,85.5);M(177.4,80.3);L(176.5,85);
            M(185.8,79.9);L(185.7,84.6);M(193.9,79.4);L(192.8,85.8);
            stroke(1.6,black());
        }else if(g.key==3261){
            M(120.4,195.5);L(129,193.4);L(129,201.6);L(122.6,202.6);
            close();enamel(g.skull,154.);
            M(92.6,180);C(93,162.4,115,146.9,132,146.6);
            C(151,146.9,164.1,158,163.75,174.7);
            L(163.4,180.8);L(167.9,190.7);
            C(159.6,190.9,140.7,200.0,129.9,206.7);
            L(129,193.5);L(120.2,197.6);L(124.2,208.1);
            C(122.5,209.1,118.1,212.5,114.5,212.5);
            C(99.5,207.2,92.5,196.1,92.6,180);close();
            color(black());cairo_set_line_width(c,1.64);cairo_stroke_preserve(c);
            enamel(g.skull,154.);
            M(129,163);C(132.9,155.2,144,167.4,144.35,175.2);
            C(145,185,125.3,175.8,129,163);close();
            M(148.8,156.3);C(150.8,151.6,161.4,157.9,160.5,169.1);
            C(159.6,178.7,146.3,163.3,148.8,156.3);close();
            M(151.1,170.8);C(154.2,172,162.5,177.1,162,179.8);
            C(159.7,183.3,152.7,187.6,151.4,183.5);
            C(152.8,177.7,152.8,174.4,151.1,170.8);close();fill(black());
            M(119.5,174);C(121.3,180.8,129.6,180,130,183.2);
            C(127.8,186.4,122.8,185.9,117.9,188.1);
            M(109.8,199.2);C(116.5,200.4,123.4,196.9,130.5,193.5);
            M(128.8,194.7);C(128.1,200,129.7,208.6,131.3,212.6);
            M(120.9,198.4);L(124,208.5);
            M(137.4,197.5);L(139,203.1);M(146.7,192.8);L(148.9,198.5);
            M(156.8,187.2);L(159.6,193.4);M(162.4,185.4);L(165.1,192.5);
            stroke(1.27,black());
        }
    }
    void support(const Gesture& g) {
        // At first only the end appears. After the turn both slender
        // shafts clear the left face. Their far ends stay behind stone.
        if(g.key<3327)return;
        Layer save(c);
        Point toe=g(g.source[7]);
        Point shift=toe-g.source[7];
        int j=g.key-3327;
        constexpr double top[]={306,295,289,288,284,277};
        constexpr double bottom[]={328,320,316,310,305,293};
        constexpr Point root[]={{154,323},{141,320},{132,326},{122,335},{116,338},{106,343}};
        constexpr Point outer[]={{139,332},{122,330},{113,333},{102,341},{96,345},{90,353}};
        Point a=root[j]+shift;
        Point b=outer[j]+shift;
        if(j>=4){
            // The end of the shaft follows the heel. Pin the knee.
            cairo_translate(c,shift.x,shift.y);
            a=root[j];b=outer[j];
        }
        cairo_rectangle(c,76,269,96,94);clip();
        Color bone=tone(0xdcc6a4,0xbfbfbf);
        if(j>=4) {
            // The lower shaft separates below the knee. The width of
            // the fork is largest before the straight-arm extension.
            if(j==4){
                move(174,280);curve(152,297,134,315,116,332);
                curve(111,334,109,341,113,343);
                curve(118,344,124,340,130,339);
                curve(142,331,164,311,175,302);close();
            }else{
                move(174,275);curve(150,294,124,317,104,338);
                curve(98,340,98,348,102,349);
                curve(106,350,109,346,114,345);
                curve(127,332,150,315,175,296);close();
            }
            fillEdge(bone,1.52,black());
            if(j==4){
                move(174,290);curve(156,305,141,317,121,336);
                curve(143,322,161,307,174,297);
            }else{
                move(174,279);curve(151,299,125,320,109,339);
                curve(135,317,153,301,174,286);
            }
            close();fill(black());
        }else{
            move(175,top[j]-2);
            curve(165,top[j]+4,a.x+8,a.y-11,a.x-2,a.y-3);
            curve(a.x-7,a.y,a.x-8,a.y+7,a.x+1,a.y+6);
            curve(a.x+5,a.y+6,a.x+7,a.y+4,a.x+9,a.y+3);
            curve(a.x+18,a.y-6,161,bottom[j]+6,175,bottom[j]-2);close();
            fillEdge(bone,1.48,black());
            move(174,top[j]+6);curve(160,top[j]+16,a.x+14,a.y-8,a.x+3,a.y+2);
            stroke(1.33,black());
        }
        move(b.x+.4,b.y);curve(b.x-2,b.y-4,b.x+1,b.y-10,a.x-2,a.y-3);
        curve(a.x-6,a.y+1,a.x-4,a.y+5,a.x-8,a.y+5);
        curve(b.x+4,b.y+2,b.x+1,b.y+2,b.x+.4,b.y);
        close();fillEdge(bone,1.44,black());
        // The receding toe group is first hidden by the face of the
        // marker, then turns towards the bottom of the frame.
        constexpr Point next[]={{165,330},{153,332},{146,334},{136,339},{131,340},{115,346}};
        Point joint=next[j]+(j<4?shift:Point{});
        move(a.x+6,a.y+1);curve(a.x+8,a.y-1,joint.x+4,joint.y-6,joint.x+10,joint.y-2);
        curve(joint.x+11,joint.y+2,joint.x+7,joint.y+6,joint.x+2,joint.y+7);
        line(a.x+3,a.y+7);close();fillEdge(bone,1.33,black());
        oval(joint.x+15,joint.y+5,7.8,4.1,j==5?11:-27);fillEdge(bone,1.24,black());
        oval(joint.x+26,joint.y+6,5.7,3.1,j==5?8:-10);fillEdge(bone,1.24,black());
        if(j>=4){
            oval(joint.x+34,joint.y+6,4.,2.35,10);
            fillEdge(bone,1.18,black());
        }
    }
    // Behind the slab the pelvis changes width while the bevel stays
    // fixed. Two moving controls enter the stationary occluding edge.
    void behindCap(const Gesture& g){
        if(g.key<3328 || g.key>3332)return;
        int j=g.key-3328;
        constexpr double left[]={176.9,174.,170.,167.3,163.1};
        constexpr double bottom[]={177.,173.,168.2,163.8,158.5};
        Point a=g({left[j],184.5}),b=g({bottom[j],198.1});
        Point corner={170.6,201.6},end={192.,190.1};
        double t=std::min(1.,(end.x-b.x)/(end.x-corner.x));
        Point edge=mix(end,corner,t);
        m(a);curve(a.x+.2,189.,b.x+1.,196.,b.x,b.y);
        if(j<2)l(edge);else{line(b.x-2.7,202.4);l(corner);}
        l(end);line(208,190.1);l(g({201.,185.4}));close();
        enamel(g.skull,154.);
        m(a);curve(a.x+.2,189.,b.x+1.,196.,b.x,b.y);
        if(j<2)l(edge);else line(b.x-2.7,202.4);
        stroke(1.36,black());
        m(corner);l(end);line(212,190.2);stroke(1.04,black());
    }
    void thrower(const Cue& cue){
        if(!show.skull&&!show.thrower)return;
        Layer restore(c);
        Gesture g(survey,cue);
        if(show.skull!=show.thrower){
            // Inspection cutaway. The crop follows the cranial mass and
            // includes the visible fingers where they lie across it.
            if(show.thrower)cairo_rectangle(c,-4,-4,496,368);
            oval(g.skull.x,g.skull.y+3,43,45);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);clip();
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
        }
        if(cue.drawing>=3277 && cue.drawing<3293 && show.skull){
            int accent=(cue.drawing-3277)%4<2?3277:3287;
            trace(accent,4);fill(black());
            if(accent==3287)lineTo({126.9,123.5},{131.2,117.3},1.46,black());
        }
        if(show.thrower)support(g);
        {
            Layer penBoundary(c);
            // The smooth crown now owns the outer edge as well as its
            // openings. Keep the older measured rim out of that pass.
            if(show.skull && (g.key==3261||g.key==3277)){
                cairo_rectangle(c,-3,-3,494,366);
                if(g.key==3261){
                    m(g({82,131}));l(g({173,131}));l(g({173,188}));
                    l(g({143,191}));l(g({117,200}));l(g({82,200}));
                }else{
                    m(g({121,29}));l(g({211,29}));l(g({211,79}));
                    l(g({180,80}));l(g({156,83}));l(g({121,86}));
                }
                close();
                cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
                clip();cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
            }
            bones(g.key,g,g.skull,154);
        }
        if(show.thrower)behindCap(g);
        if(show.skull)expression(g);
    }
    void missile(double t){
        if(!show.skull)return;
        Flight f(t);
        if(f.key>=3336 && f.key<=3340){
            pose(f.key,4,f);fill(black());
        }
        bones(f.key,f,f.centre,83);
    }

    // In the late reaction the head turns before the body. Bending the
    // exposed neck distributes the rotation. Toes stay on the same limb.
    struct Look {
        int k;
        Point origin,dest;
        double angle;
        static Point at(double t) {
            return motion(t,{{3380,245,132},{3381,245,132},{3382,229,136},
                {3383,223,143},{3384,217,148},{3385,210,156},{3386,210,156}});
        }
        static double tilt(double t){
            return rad*track(t,{{3380,0},{3381,0},{3382,-9},{3383,-20},
                                  {3384,-31},{3385,-42},{3386,-42}});
        }
        explicit Look(double t):k(drawingKey(int(std::round(t)))),origin(at(k)),
            dest(at(t)),angle(tilt(t)-tilt(k)){}
        Point operator()(Point p)const{
            Point head=dest+turn(p-origin,angle);
            Point body=mix(head,p,range(p.y,origin.y+22,208));
            // Only the undersides of the curled claws project below
            // the limb. Preserve the upper, weight-bearing contacts.
            body.y-=.83*range(body.y,293,298);
            return body;
        }
    };

    // Compute the entire wash before rounding. The low-amplitude error
    // distribution is fixed to the gate. It never touches the negative
    // spaces, pale apertures or the disc visible behind the silhouette.
    void plumage(Point eye,bool bare){
        Layer local(c);
        clip();
        cairo_identity_matrix(c);
        double x0,y0,x1,y1;
        cairo_clip_extents(c,&x0,&y0,&x1,&y1);
        int x=int(std::floor(x0)),y=int(std::floor(y0));
        int width=int(std::ceil(x1))-x,height=int(std::ceil(y1))-y;
        if(!width || !height)return;
        Sheet patch(width,height);
        double scale=cairo_image_surface_get_height(cairo_get_target(c))/360.;
        auto pixels=patch.data();
        int stride=cairo_image_surface_get_stride(patch.surface);
        auto spread=[](unsigned x,unsigned y){
            unsigned seed=x*0xb2d07b5dU+y*0x4f1bbcdfU;
            seed^=seed>>16;seed*=0x85ebca6bU;
            seed^=seed>>13;seed*=0xc2b2ae35U;
            return ((seed^(seed>>16))&65535)/65536.-.5;
        };
        for(int j=0;j<height;++j){
            auto row=reinterpret_cast<uint32_t*>(pixels+stride*j);
            int v=y+j;
            double h=(v+.5)/scale;
            double depth=unit(h/360.);
            for(int i=0;i<width;++i){
                int u=x+i;
                double r=std::hypot((u+.5)/scale-eye.x+17,h-eye.y+12)/(bare?69:154);
                double shade=range(r,0.,.91);
                double overlap=bare?range(h,260,275):window(h,260,275,299,313);
                double offset=.5+1.65*spread(u/4,v/4)+.87*spread(u/2,v/2)+.64*spread(u,v);
                auto level=[&](double lit,double mid,double dark,double bark,double wood){
                    double feather=lerp(lerp(lit,mid,range(shade,0,.5)),dark,range(shade,.5,1));
                    double support=lerp(bark,wood,unit((depth-.5)*2));
                    return uint32_t(lerp(feather,support,overlap)+offset);
                };
                row[i]=0xff000000U|(level(43,26,10,30,9)<<16)
                                     |(level(32,19,8,21,7)<<8)
                                     |level(67,47,32,54,27);
            }
        }
        cairo_surface_mark_dirty(patch.surface);
        cairo_set_source_surface(c,patch.surface,x,y);
        cairo_paint(c);
    }
    template<class Transform>
    void bird(int k,const Transform& motion){
        if(!show.owl)return;
        bool bare=k>=3367;
        Point eye=motion(k==3333?Point{239,151}:k==3341?Point{240,152}:Look::at(k));
        // Positive winding loops are interiors of the dark silhouette.
        // Colour only those apertures. Never paint a disc over the lids.
        for(const auto& loop:survey.get(k,2)){
            double area=0;
            Point middle{};
            Ring moved;
            for(size_t i=0;i<loop.size();++i){
                Point p=loop[i],q=loop[(i+1)%loop.size()];
                area+=p.x*q.y-p.y*q.x;
                middle=middle+p;
                moved.push_back(motion(p));
            }
            if(area<4)continue;
            middle=middle*(1./loop.size());
            if(middle.y>185 && (!bare||middle.y>249))continue;
            path(moved);
            if(flat){fill(0xd2d2d2);continue;}
            if(middle.y<183){
                Gradient iris(eye.x-5,eye.y-9,36);
                iris.at(0,0xffffdd);iris.at(.5,0xffda89);iris.at(1,0xe9994d);
                fill(iris);
            }else{
                Gradient down(227,192,85);
                down.at(0,0xffedcd);down.at(.72,0xedc89e);down.at(1,0xd69876);
                fill(down);
            }
        }
        pose(k,2,motion);
        if(flat)fill(black());
        else plumage(eye,bare);
    }
    void reaction(int drawing){
        if(!show.owl || drawing<3387)return;
        // Two alternating drawings of emphasis lines. A very short
        // stroke actually crosses the edge of the moon in each pose.
        if(((drawing-3387)/2)%2==0){
            trace(3387,4);fill(black());
            lineTo({169,99.7},{174.4,104.1},1.94,black());
            lineTo({212.5,83.7},{212.95,89.2},2.,black());
        }else{
            trace(3390,4);fill(black());
            lineTo({268.9,181.3},{271.0,182.8},1.44,black());
            lineTo({155.3,114.9},{158.5,117.4},1.35,black());
            lineTo({197.1,219},{199.2,216.9},1.29,black());
        }
    }
    void cloud(const Cue& cue){
        if(!show.feathers)return;
        int k=cue.drawing;
        double speed;
        if(k<=3348){
            constexpr double outward[]={30,35,35,38,39,35,4};
            speed=outward[k-3342];
        }else{
            constexpr double opening[]={9,11,15,19,22,20,21,25,29,31,36,38,45,17};
            speed=opening[k-3357];
        }
        Scatter scatter{{244,210},speed*cue.phase(),k};
        for(const Ring& loop:survey.get(k,3)){
            // One falling shaft starts against the lower edge of the
            // perch. Translate its whole outline so its root releases
            // together with its tip instead of stretching back to wood.
            bool loose=k==3368 && std::all_of(loop.begin(),loop.end(),[](Point p){
                return p.x>207 && p.x<223 && p.y>297 && p.y<321;
            }) && std::any_of(loop.begin(),loop.end(),[](Point p){return p.y>318;});
            Ring moved;
            moved.reserve(loop.size());
            for(Point p:loop)
                moved.push_back(loose?p+Point{-12,39}*cue.phase():scatter(p));
            path(moved);
        }
        fill(tone(k>=3346 && k<=3359?0x04030b:0x0d0a21,0x121212));
        if(k>=3363 && k<=3365){
            // Short foreground contacts on both apertures, beak and
            // right side of the ruff. They lift off the stationary face.
            for(const Ring& loop:survey.get(k,6)){
                Point centre{};
                for(Point p:loop)centre=centre+p;
                centre=centre*(1./loop.size());
                // The edge under a contacting pupil belongs to the
                // photographed aperture. Do not carry it across the eye
                // with the much faster loose shaft over the temple.
                Point delta=scatter(centre)-centre;
                if(k==3364 && centre.y>122 && centre.x>221 && centre.x<267)
                    delta={0,0};
                if(k==3363 && centre.y>121){
                    Point release=centre.x<238?Point{-9,-6}:Point{7,-5};
                    if(centre.x>=238 && centre.x<258)release={.7,-1.};
                    delta=release*cue.phase();
                }
                Ring lifted;
                for(Point p:loop)lifted.push_back(p+delta);
                path(lifted);
            }
            fill(tone(0x0d0a21,0x121212));
        }
    }
    void onBranch(const Cue& cue){
        int k=cue.drawing;
        double t=cue.pose();
        if(k<=3341){
            if(k<=3340)bird(3333,[](Point p){return p;});
            else bird(3341,[](Point p){return p;});
            if(k>=3335)missile(t);
        }else if(k<=3348){
            cloud(cue);
            if(k==3342)missile(3342);
        }else if(k<=3356){
            if(show.feathers)paint(0);
        }else{
            Look turn(std::max(3367.,t));
            bird(turn.k,turn);
            if(k>=3361&&k<=3366)missile(6701.-t);
            if(k<=3370)cloud(cue);
            reaction(k);
        }
    }
};
}
