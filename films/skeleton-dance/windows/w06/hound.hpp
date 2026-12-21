#pragma once
#include "pose.hpp"

namespace playphraseme::howl {

struct Hound : Brush {
    const Step& step;
    bool flat;
    Hound(cairo_t* context, const Step& time, bool monochrome):
        Brush(context),step(time),flat(monochrome) {}

    void coat() {
        // The enclosing contour turns through the jaw and ear notches.
        // Remove enclosed views of the set from this same coverage before
        // shading it. This also keeps the two ankle openings transparent.
        for (int i=Back;i<=TailAbove;++i)
            step.trace(*this,Edge(i),i==TailAbove?Back:Edge(i+1),i==Back);
        close();
        fill(0xffffff);
        // In the fastest flick the photographic line gets thinner than
        // one camera sample. The half-tone curves alone would meet before
        // the real end. Restore the measured width on the coverage plane.
        auto tipWidth=[](int d) {
            if (d==1502) return .6;
            if (d==1503) return 1.06;
            if (d==1504) return 1.01;
            if (d==1505) return 1.3;
            if (d>=1496 && d<=1500) return .46;
            if (d>=1583 || (d>=1484 && d<=1494)) return .47;
            return 0.;
        };
        double thickness=lerp(tipWidth(step.from.drawing),tipWidth(step.to.drawing),
                              step.fraction(TailBelow));
        if (thickness>0.) {
            step.trace(*this,TailBelow,TailAbove,true);
            step.trace(*this,TailAbove,Back);
            stroke(thickness,0xffffff);
        }
        Layer keep(c);
        cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
        for (Edge slit:{FrontSlit,HindSlit,Fold,EarSlit}) {
            step.trace(*this,slit,Edge(slit+1),true);
            step.trace(*this,Edge(slit+1),slit);
            close();
            fill(0xffffff);
        }
    }

    void aperture(Eye a, Eye b) {
        // The far eye is squeezed out against the forehead, not moved to
        // the middle of the head. Keep its last projected crescents small.
        double t=step.fraction(Bridge);
        if (a.light==0. && b.light==0.) return;
        if (a.light==0. || b.light==0.) {
            const Eye& visible=a.light ? a : b;
            const Eye& here=a.light ? step.from.near : step.to.near;
            const Eye& there=a.light ? step.to.near : step.from.near;
            Point centre=(visible.top+visible.bottom+there.top+there.bottom-here.top-here.bottom)*.5;
            Eye& closed=a.light?b:a;
            closed.top=closed.bottom=centre;
            closed.position=visible.position;
        }
        Point crown=mix(a.top,b.top,t),axis=mix(a.bottom,b.bottom,t)-crown;
        double length=std::hypot(axis.x,axis.y);
        if (length<.05) return;
        Layer keep(c);
        shift(crown.x,crown.y);
        cairo_rotate(c,std::atan2(-axis.x,axis.y));
        double l=lerp(a.left,b.left,t),r=lerp(a.right,b.right,t);
        // Preserve the ink margin at the outer corner. In the four note
        // poses the slit rolls independently of the upper lid.
        auto lid=[](int d) {
            switch (d) {
                case 1438:return Point{.96,.082};
                case 1502:return Point{.92,.024};
                case 1503:return Point{.89,.39};
                case 1504:return Point{.95,.15};
                case 1505:return Point{.98,.041};
                default:return Point{.96,0};
            }
        };
        Point roll=mix(lid(step.from.drawing),lid(step.to.drawing),t);
        l*=roll.x;
        r*=roll.x;
        double pupil=lerp(a.along,b.along,t),width=lerp(a.across,b.across,t);
        // The narrow oval turns into two wedges split by one black bar.
        // Both white surfaces are clipped to the same rolling aperture.
        double pinch=range(width/(.5*(l+r)),.68,1.03);
        double k=lerp(.57,.35,pinch);
        move(0,0);
        curve(r*k,0,r,.26*length,r,.5*length);
        curve(r,.81*length,r*k,length,0,length);
        curve(-l*k,length,-l,.84*length,-l,.56*length);
        curve(-l,.3*length,-l*k,0,0,0);
        close();
        clip();
        const double light=lerp(a.light,b.light,t);
        if (flat) paint(blend(0x111111,0xececec,light));
        else {
            Gradient glow(0,0,0,length);
            glow.at(0,blend(0x25182e,0xffffef,unit(light*1.19)));
            glow.at(.52,blend(0x221631,0xfff4c9,unit(light*1.17)));
            glow.at(1.,blend(0x1d132c,0xffdf9c,unit(light*1.19)));
            paint(glow);
        }
        if (width>0 && pupil>0) {
            oval(lerp(a.offset,b.offset,t),lerp(a.position,b.position,t)*length,width,pupil,
                 roll.y/rad);
            fill(flat?0x111111:0x100d25);
            // On the turn back a short transverse bar still meets the
            // rolling pupil, breaking the exposed white into three pieces.
            if (step.from.drawing==1587 || step.to.drawing==1587) {
                double v=(step.from.drawing==1587 ? 1.-t : 0.)+
                         (step.to.drawing==1587 ? t : 0.);
                for (double u : {.288,.71}) {
                    move(-l,u*length);
                    curve(-l*.36,(u-.038)*length,r*.46,(u+.018)*length,r,u*length);
                    stroke(1.61*v,flat?0x111111:0x100d25);
                }
            }
        }
    }

    void draw(const Cue& cue) {
        Layer keep(c);
        cairo_rectangle(c,24,39,338,303);
        clip();
        // The lift passes through a small bob. Two isolated returns
        // lean a little farther to screen right.
        // Register the nose to those exposures without sliding the soles
        // or shifting the moon. The shoulder takes a share of the turn.
        double time=cue.pose();
        Point reach=motion(time,{{1495,0,0},{1496,.83,.57},{1497,-.73,-.49},{1498,0,0},
                                  {1517,0,0},{1518,1.76,.58},{1519,0,0},
                                  {1524,0,0},{1525,1.51,.42},{1526,0,0}});
        if (reach.x!=0.) {
            auto slope=reach*(1./265.);
            cairo_matrix_t tilt{1,0,-slope.x,1.-slope.y,320.*slope.x,320.*slope.y};
            cairo_transform(c,&tilt);
        }
        // A single incident field gives the extended throat and the lower
        // lip the same reflected warmth. The rim is inset into the fur.
        Gradient fur(274,50,184,325);
        fur.at(0.,flat?0x111111:0x241935);
        fur.at(.42,flat?0x111111:0x14112b);
        fur.at(.78,flat?0x111111:0x0a0a21);
        fur.at(1.,flat?0x111111:0x08071b);
        silhouette([&]{coat();},fur,{-.48,.90},0xffdfbd,flat?0.:.52);
        aperture(step.from.far,step.to.far);
        aperture(step.from.near,step.to.near);
    }
};
} // namespace playphraseme::howl
