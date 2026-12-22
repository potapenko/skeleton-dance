#pragma once
#include "distance.hpp"

namespace playphraseme::depth {
// A foot is the projected place where the solid enters the ground.
// The same irregular soil line masks the buried part and roots the
// grass in front of it. No lower outline is painted across the field.
struct Foot {
    Point left,right;
    double roughness;
    unsigned seed;
    double surface(double x)const{
        double u=(x-left.x)/(right.x-left.x);
        double phase=double(seed%47);
        double ridge=.49*std::sin(x*.67+phase)+.26*std::sin(1.37*x-phase*.45)
                    +.21*std::sin(2.77*x+phase*.09)+.15*std::cos(.31*x+phase);
        return lerp(left.y,right.y,u)+roughness*ridge;
    }
    void mask(cairo_t* c,double top,double margin)const{
        const double l=left.x-margin,r=right.x+margin;
        cairo_move_to(c,l,top);cairo_line_to(c,r,top);
        for(double x=r;x>l;x-=.32)cairo_line_to(c,x,surface(x));
        cairo_line_to(c,l,surface(l));cairo_close_path(c);cairo_clip(c);
    }
};

struct Turf : Brush {
    bool flat;
    Turf(cairo_t* context,bool unlit):Brush(context),flat(unlit){}
    Color tone(Color colour,unsigned value)const{return flat?value*0x010101:colour;}
    void wash(const Gradient& gradient,unsigned value){
        if(flat)fill(value*0x010101);else fill(gradient);
    }
    void haze(Point p,double w,double h,Color colour,double alpha){
        if(!flat)halo(p,w,h,colour,alpha);
    }
    void contact(const Foot& foot,Color shade,double density){
        if(flat)return;
        const double w=foot.right.x-foot.left.x;
        auto centre=mix(foot.left,foot.right,.5);
        Layer save(c);
        shift(centre.x,centre.y);
        rotate(std::atan2(foot.right.y-foot.left.y,w)/rad);
        haze({-.11*w,.12},w*.92,2.8+foot.roughness,shade,density*.49);
        haze({-.22*w,.31},w*.54,1.36+foot.roughness,shade,density*.72);
    }
    // Project the exposed height onto the terrain in the measured direction.
    // The penumbra grows away from the stone. It vanishes before the next
    // patch of grass, without a stroke along the contact itself.
    void cast(const Foot& foot,double height,Point direction,Color colour,double density){
        if(flat||density<=0)return;
        Point a=foot.left,b=foot.right,v=direction*height;
        double width=b.x-a.x;
        if(v.y<=0||width<=0)throw std::invalid_argument("Shadow must land on the ground");
        double spread=width*.16;
        m(a);l(b);l(b+v+Point{spread,1.5});l(a+v-Point{spread,0});close();
        // Project to the ray and the foot in a sloping local basis.
        double slope=(b.y-a.y)/width;
        double length=v.y-slope*v.x;
        if(length<=.05)throw std::invalid_argument("Shadow lies above the soil");
        double k=length/(1.+slope*slope);
        Gradient cast(a.x,a.y,a.x-k*slope,a.y+k);
        cast.at(0,colour,density);cast.at(.36,colour,density*.63);
        cast.at(.79,colour,density*.14);cast.at(1,colour,0);
        fill(cast);
    }
    // Short groups grow from a single root. Bending only the tips avoids
    // a fringe of disconnected marks on the contact shadow.
    void fringe(const Foot& foot,double height,Color low,Color high,double strength){
        Random rnd{foot.seed};
        double u=foot.left.x-height*.65;
        while(u<foot.right.x+height*.81){
            const double lift=height*rnd.between(.28,1.04);
            const double lean=rnd.between(-.28,.47);
            int blades=2+int(rnd.next()*4);
            for(int i=0;i<blades;++i){
                Point base{u+rnd.between(-.64,.61),0};
                base.y=foot.surface(base.x)+rnd.between(.25,1.63);
                double h=lift*rnd.between(.4,1.14);
                double dx=(lean+rnd.between(-.39,.38))*h;
                Point tip=base+Point{dx,-h};
                double size=rnd.between(.17,.39);
                band(base,base+Point{.08*dx,-.38*h},tip-Point{.55*dx,-.19*h},tip,
                     size,size*.92,size*.43,0,7);
                auto col=blend(low,high,rnd.between(.08,.9));
                fill(tone(col,60),strength*rnd.between(.44,.94));
            }
            u+=rnd.between(.57,1.78);
        }
    }
};
} // namespace playphraseme::depth
