#pragma once
#include "curves.hpp"

namespace four_faces {

// Phase is distance out from behind the slab in drawing intervals.
// One pair passes the bevel, the other runs out laterally below it.
struct Entrance {
    double phase=-1;
    bool open=false;
    Entrance(int solo,const Cue& cue) {
        int k=cue.drawing;
        double u=cue.pose();
        if(k>=solo&&k<solo+14)
            phase=std::min({3.,u-solo,solo+13.-u});
        if(k>=3594 && k<3645) {
            if(k<3597) phase=u-3594;
            else if(k<3640)phase=3;
            else if(k==3640)phase=3.-cue.phase();
            else if(k==3641)phase=2;
            else phase=3644.-u;
            // Two exposures of each drawing. It is a switch on the
            // rattle, not a dissolve or an invented half-smile.
            open=k>=3599 && k<3629 && (k-3599)%4<2;
        }
        if(k==solo+13||k==3644)phase=0;
    }
};

struct Face: Pencil {
    int id;
    bool high, right;
    Entrance current;
    bool solo;
    static constexpr std::array<int,4> launch={3578,3530,3546,3562};
    Face(cairo_t* cr,bool mono,int index,const Cue& cue)
        :Pencil(cr,mono),id(index),high(index<2),right(index%2),
         current(launch[index],cue),solo(cue.drawing<3594) {}

    Point pivot(double p) const {
        // Separate screen-space channels. Never centre the two pairs
        // on the stone or equalise the heights of their cheek hinges.
        switch(id) {
        case 0:return motion(p,{{0,190.5,201.9},{1,165.3,180.3},{2,143.9,159},{3,120,132}});
        case 1:return motion(p,{{0,282.3,202.7},{1,302.5,181.0},{2,326.8,159.7},{3,351,133}});
        case 2:return motion(p,{{0,180.9,287.8},{1,147.7,282.7},{2,112.8,272},{3,81,251}});
        default:return motion(p,{{0,289.5,288.9},{1,320,282.5},{2,357.7,272.3},{3,390,252}});
        }
    }
    void nod() {
        auto p=current.phase;
        if(p<0)return;
        Point now=pivot(p);
        if(solo&&high)now=now+Point{right?1.1:-.89,1.29}*range(p,1.,3.);
        if(!high)now=now+Point{right?-.7:.72,solo?.8:.37}*range(p,1.,3.);
        if(current.open && !high)now.y-=.45;
        Layer origin(c);
        shift(now.x,now.y);scale(right?-1:1,1);
        // The cranium foreshortens on the first turn. The lower faces
        // expose the outer corner of one aperture at the side of the slab.
        double a=range(p,0,1), e=range(p,1,2),r=range(p,2,3);
        if(high) {
            rotate(-3.75*(1-r)-2.5*(1-e));
            scale(.932+.044*a+.024*r,.97+.03*r);
        }else{
            rotate(-6.35*(1-r)-6.*(1-e));
            scale(1.025-.025*r,1.01-.01*r);
        }
        if(p>2.) neck(p,now);
        if(p>.38)jaw(current.open);
        brow(current.open);
        if(p>.38 && p<1.46) {
            // On the shallow turn the corner falls across the visible
            // edge of the teeth. It also shows on the reverse exposure.
            move(-12.8,30.5);curve(-12,35,-7,39.1,1,43.7);
            curve(-6,34,-6,30.3,-12.8,30.5);close();fill(dark());
        }
        sockets(current.open);
    }

    void neck(double p,Point now) {
        // Interlocking vertebrae. These emerge from the stone side of
        // the jaw. The last scallop is shorter on both upper runs.
        Layer local(c);
        double stretch=range(p,2,3);
        if(high) {
            shift(29,34);
            // Keep the far tip in the bevel's frame during extension.
            double dx=right?now.x-282.-29.:190.-now.x-29.;
            double dy=191.-now.y-34.;
            rotate(std::atan2(dy,dx)/rad+4.-2.*(1-stretch));
            scale(std::hypot(dx,dy)/45.,.92+.08*stretch);
            move(-5,-4);curve(3,-6,6,-3,10,-5);
            curve(14,-7,16,-4,21,-5.5);
            curve(26,-7.4,26,-4,31,-5.6);
            curve(34,-7,36,-5,36,-3);
            curve(39,-2,42,-6,45,-3);
            line(40,7.8);curve(37,3,36,9,32,7);
            curve(25,11,27,4.2,22,6.5);
            curve(19,7.8,17,3.7,14,6.5);
            curve(11,8.2,10,6,7,7);line(-6,6);close();
            greyLight({16,-1},32,1.33);
            move(4,-4);curve(2,-2,4,4,6,7);
            move(13,-5);curve(11,-1,10,4,14,6.7);
            move(30,-5.6);curve(26,-4.2,33,3,28,6.4);
            stroke(1.28,dark());
        } else {
            shift(29,26.3);
            double dx=right?now.x-293.-29.:180.-now.x-29.;
            double dy=292.-now.y-26.-12.;
            rotate((1.-stretch)*5.6+std::atan2(dy,dx)/rad);
            scale(dx/65.,1.);
            move(-3,1);curve(3,-4,5,-1,8,-.5);
            curve(11,-2,12,2,15,1);curve(18,-2,18,4,21,5);
            curve(25,6,26,3,29,5);curve(33,5,33,8,36,6);
            curve(39,3,41,10,45,6);curve(49,2,51,9,56,6);
            curve(59,4,61,8,65,4);line(65,20);
            curve(62,23,58,19,55,20);curve(51,22,51,18,48,19);
            curve(44,22,40,17,37,19);curve(32,16,30,21,27,19);
            curve(23,20,19,19,17,16);curve(13,16,12,17,10,14);
            curve(6,15,5,12,1,11);line(-3,10);close();
            greyLight({27,6},42,1.33);
            move(7,-.6);curve(10,3,5,8,3,11);
            move(14,1);curve(15,8,9,8,8,13);
            move(26,5);curve(31,10,23,15,20,18);
            move(39,5.4);curve(43,7,42,16,40,19);
            move(50,5.7);curve(54,7,50,17,52,20);
            move(60,6);curve(63,10,60,17,61,20);
            stroke(1.19,dark());
        }
    }

    void porcelain() {
        greyLight({0,5},45,1.51,{right?.16:-.22,-.37});
    }
    void jaw(bool open) {
        Layer state(c);
        double emerge=1.-range(current.phase,.35,2.);
        shift((high?3.5:-3.6)*emerge,-2*emerge);
        scale(1.,1.-.12*emerge);
        if(!high){shift(1.,-1.3);scale(1.01,.985);}
        if(right)shift(.1,-.3);
        if(current.phase<1.46){
            // Narrow projected return at the first opening. The slab
            // still covers the middle and far side of the mandible.
            move(-21,24);curve(-21,37,-11,42,-2,49);
            curve(5,54,10,56,13,48);line(21,32);line(3,13);close();
            porcelain();
            move(-15,24);curve(-13,36,-7,42,4,49);
            curve(7,49,9,45,7,42);line(-5,23);close();fill(dark());
            return;
        }
        // Outside of the mandible, with a flatter lower shelf on closure.
        if(open) {
            move(-24,21);curve(-26,34,-9,36,-6,49);
            if(high)curve(-1,60,15,66,23,63);
            else curve(-1,54,13,61,22.7,62);
            curve(32,58,31,48,37,43);
            curve(39,39,31,37,33,27);curve(35,19,32,12,30,7);
        } else {
            move(-22,23);curve(-22,33,-5,38,-4,49);
            line(-4,55.7);curve(3,57,12,56.4,19.3,57.2);
            curve(24,55,35,46,37,43);curve(40,39,32,38,33,31);
            curve(34,19,33,13,29,8);
        }
        line(2,6);close();porcelain();

        // The far and near corners remain black on the closed drawing.
        if(open) {
            move(-16.9,19);curve(-15.2,34,-7,35.2,-1.4,46.5);
            curve(11,51.5,26,48,28,38);
            curve(30,30,26,24,29,20);line(25,8);line(-6,13);close();
            fill(dark());
            move(.5,44.5);curve(6,50.6,17,51.7,23.7,46);
            curve(26.1,44,24,41.8,28,39.3);curve(29,43,28.4,44,26.8,46.5);
            curve(23,51,11,57,0,49);close();
            greyLight({0,5},45,.85,{right?.16:-.22,-.37});
            move(-1,44.5);curve(-1,46,-1.3,50,0,52);
            move(5,47);line(7,54);move(15.5,48);line(17.1,55);
            move(25.6,44);line(27.4,51);move(28.5,37);line(30.2,46);
            stroke(1.25,dark());
        } else {
            move(-14.1,25.5);curve(-10,37,-5,44,0,49);
            curve(5,52,2,45,.5,42);line(-4,26);close();fill(dark());
            move(25,12);curve(32,13,28,26,30,36);
            curve(29,42,25,39,24,35);line(20,22);close();fill(dark());
            move(2,39);line(5,49);move(9,39);line(12,45.6);
            move(17.8,36);line(21.4,42.8);move(23.4,32);line(26.5,37.3);
            stroke(1.42,dark());
        }
    }
    void brow(bool open) {
        Layer state(c);
        if(open)shift(-.6,-1.7);
        // The cheek tucks behind the cap first. On the furthest
        // drawing only a sliver of its hook projects beyond the edge.
        double turn=1.-range(current.phase,.0,1.26);
        double cheek=turn*(high?1.1:7.);
        if(!high)shift(-.35,-.1);
        if(right)shift(.45,-.7);
        // The upper profile, malar projections and four upper teeth
        // share one surface. The crease above the long socket shortens
        // when the mouth opens.
        move(-27+cheek,20);
        if(high) {
            curve(-36,8,-42,-2,-28,-20);
            curve(-21,-30,-10,-35.8,3,-35.1);
            curve(24,-34.4,35.6,-18,34.6,2.7);
        } else {
            curve(-36,6,-42,-8,-31,-22);
            curve(-25,-32,-11,-35.9,1,-35.3);
            curve(24,-35.2,35.8,-20.8,34.7,-.7);
        }
        if(high) {
            curve(42,3,41,9,36,12.1);
            curve(32,14.6,25,12.4,22.6,18.1);
        } else {
            curve(43,-2,44,9,36,10.8);
            curve(29,11.8,26,14,24,18);
        }
        if(open) {
            curve(19.8,23,23.1,26.6,21.4,31.1);
            curve(15.5,36.4,5,40.8,-.8,39.5);
            curve(-4.6,38,-7.1,33,-10.2,29.2);
            curve(-16,25.5,-21,34,-26.4,28.7);
        } else {
            curve(21,23,24.4,28.7,23.1,32.1);
            curve(20.6,36.9,6.6,43.8,-2.9,41.5);
            line(-6,32.1);curve(-12.4,28,-15,29.4,-23,32.7);
            curve(-28+cheek,35.3,-28.9+cheek,31,-27+cheek,20);
        }
        close();porcelain();
        move(-27+cheek,20);curve(-25.2+cheek,19.2,-23.5+cheek,15,-24.6+cheek,12.9);
        if(high) {
            if(open){
                move(24.4,-8.6);curve(25.3,-5,29,-.4,35,1.);
            }else{
                double lean=1.-range(current.phase,2,3);
                move(21.4+lean*3,lerp(-7,-19,range(current.phase,.3,.85)));
                curve(22+lean*3,-12,22+lean*3,1,35,2.7);
            }
        } else {
            move(20,-21);curve(24,-18,18,-7,30,-2.1);
        }
        stroke(1.27,dark());
        if(open) {
            move(-1.1,31);line(.3,39.1);move(8.4,30);line(10,37.3);
            move(17,25.2);line(19,32);move(-14.1,28);line(-8.8,29.7);
        } else {
            move(-6.3,32);curve(-2,33.6,.3,34.7,3,33.4);
            move(2,35);line(4.1,41.9);move(10.6,32.8);line(14,39);
            move(17.2,28.6);line(21,34.4);
            move(17.9,28.7);curve(21.1,27.5,22.6,25,22.2,23);
        }
        stroke(1.25,dark());
        if(open&&!high){
            loop({{20,22},{23,20},{25,24},{24,28},{22,29}});
            greyLight({0,5},45,1.,{right?.16:-.22,-.37});
        }
    }

    void sockets(bool open) {
        Layer state(c);
        const double step=1.-range(current.phase,1.,3.);
        shift(-1.3*open+.6*right+.8*step, -2.8*open-.3*right-.6*step);
        if(!high)shift(-.7,-.93+.85*open);
        if(high)shift(-1.42*step,-1.03*step);
        // Screen-outside opening. The right and left sockets meet the
        // cheek at different angles even at the repeated closed pose.
        if(!high) {
            if(open)loop({{-19,10},{-15,6},{-11,1},{-4.7,2.5},{-1,7},{-2,14},{-16,19.7},{-19,15}});
            else loop({{-19,12},{-14,5},{-7,2.1},{-1.6,4},{-1,9},{-3,15},{-15,19.8},{-18,18}});
        } else if(right) {
            loop({{-19,9},{-11,1.7},{-7,3.2},{-1.8,7},{-4.4,15.8},{-15.5,20},{-19,17}});
        } else if(open) {
            loop({{-21,10},{-16,5},{-10,2},{-4,6},{-6,14},{-17,20},{-19,15}});
        } else {
            loop({{-19,9},{-15,4},{-9,2.2},{-3,6},{-4,14},{-14,20},{-19,19}});
        }
        fill(dark());
        // Longer inside aperture and its own brow break.
        if(!high) {
            loop({{5,1},{6.2,-4.1},{16,-5.5},{21,-2},{27.4,2},{26,7},{15,9.9},{6,7}});
        } else if(open) {
            loop({{4,-3},{9,-6},{17,-5},{26,3},{24,9},{13,9},{5,6}});
        } else if(right) {
            loop({{5,-2},{13,-5},{20,-4},{26,1},{25,7},{18,10},{7,9},{4,5}});
        } else {
            loop({{5,-1},{12,-4.5},{18,-4},{26,3},{25,8.8},{12,10},{5,7}});
        }
        fill(dark());
        // Nasal bridge is a triangular opening, never a pair of pupils.
        if(high)loop({{.2,19},{1.9,10.2},{5.8,11.8},{12.6,19.1},{9.7,23},{.6,24.5}});
        else loop({{.3,14.9},{3,10},{9.1,13.4},{14,19.4},{10.4,22.6},{2,25.1},{.1,21}});
        fill(dark());
    }
};
} // namespace four_faces
