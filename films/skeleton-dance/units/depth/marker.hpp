#pragma once
#include "turf.hpp"
#include "scene.hpp"

namespace playphraseme::depth {
// Projected corners determine the two stone faces. The crest is the
// exposed upper seam, with the return behind it. The base is a contact
// with the terrain, not a visible third face.
struct Marker {
    const char* name;
    Point shoulder,crest,corner;
    Foot contact;
    double footSeam;
    double bevel;
    void validate()const{
        if(!name||!*name||!(contact.left.x<footSeam&&footSeam<contact.right.x&&
           contact.left.y>shoulder.y&&contact.right.y>corner.y&&contact.surface(footSeam)>crest.y&&
           shoulder.x<crest.x&&crest.x<corner.x&&bevel>0&&contact.seed))
            throw std::invalid_argument("Invalid stone projection or soil contact");
    }
};

struct StonePaint {
    Color face,side,ground;
    Point cast{1.23,.36};
};

struct Mason : Turf {
    using Turf::Turf;
    void standing(const Marker& stone,StonePaint paint,double depth){
        stone.validate();
        const auto a=stone.shoulder,b=stone.crest,d=stone.corner;
        const auto& foot=stone.contact;
        const double seam=stone.footSeam,lip=stone.bevel;
        const Color face=paint.face,side=paint.side,ground=paint.ground;
        double y=foot.surface(seam);
        Point left=foot.left,r=foot.right,j{seam,y};
        auto buried=[](Point from,Point bottom){
            return bottom+(bottom-from)*(4./(bottom.y-from.y));
        };
        auto p=buried(a,left),q=buried(b,j),z=buried(d,r);
        double h=y-b.y;
        auto heel=blend(side,ground,.34);
        auto ridge=blend(face,0xffe4b2,.35);
        cast(foot,h,paint.cast,blend(side,0x272044,.32),.46-.29*depth);
        contact(foot,blend(side,0x151427,.33),.54-.21*depth);
        {
            Layer keep(c);
            foot.mask(c,std::min({a.y,b.y,d.y})-3.,12.);
            // Lay the unbroken shadow plane below the light plane so there
            // is no hairline of sky along the junction in the penumbra.
            m(p);l(a);l(b-Point{0,lip});l(d);l(z);close();
            Gradient shade(a.x,a.y,q.x,q.y);
            shade.at(0,blend(side,0x171533,.26));
            shade.at(.54,side);shade.at(.92,heel);shade.at(1,ground);
            wash(shade,66);
            // A thin broken cap above the front arris. Both side edges
            // continue below the line where the grass hides the stone.
            Point front=b+Point{.04,lip*.48};
            m(q);l(front);l(d+Point{-.16,lip*.38});l(z);close();
            if(flat)fill(0xb5b5b5);
            else {
                paintSurface(c,[&](double x,double y0){
                    double v=(y0-b.y)/h;
                    double along=lerp(b.x,seam,v);
                    double u=(x-along)/std::max(1.,lerp(d.x-b.x,r.x-seam,v));
                    double footDistance=foot.surface(x)-y0;
                    double fall=range(v,.03,1.04);
                    double edge=bell(u,.94,.21)*range(v,1,.2);
                    double stain=std::sin(x*1.11+y0*.39)+.53*std::cos(x*.72-y0*.78);
                    double fleck=std::sin(2.03*x-y0*.42)*std::cos(1.79*y0+.51*x);
                    // The bevel rolls slightly away from the light and
                    // the buried end picks up more colour from the earth.
                    double rim=.085*bell(u,.02,.046)+.13*bell(u,.98,.055);
                    return Pigment(face).toward(side,.16*fall+rim)
                        .toward(0xffe2b6,.19*edge+.11*bell(v,.07,.18))
                        .toward(ground,.65*range(footDistance,h*.41,-1.8))
                        .value(stain*(2.1-depth*1.4)+fleck*(1.-depth)*2.2);
                });
                cairo_new_path(c);
            }
            auto e=front-Point{.15,lip*.85};
            m(a);l(e);l(d);l(d+Point{-.13,lip*.53});l(front);close();
            fill(tone(blend(ridge,face,.16),199));
            if(!flat){
                band(a,mix(a,e,.21),mix(a,e,.67),e,.12,.4,.36,.1,10);
                fill(blend(side,face,.19),.67);
            }
            // Weather follows the side planes. The exposed edge fades
            // within the turf so there is no dark baseline.
            if(!flat){
                Gradient edge(b.x,b.y,b.x,y);
                edge.at(0,side,.75);edge.at(.55,heel,.42);edge.at(.96,heel,0);
                m(a);l(p);m(d);l(z);lineWash(edge,.62*(1.-depth*.49));
                band(front,mix(front,d,.31),mix(front,d,.73),d,.05,.24,.14,0,12);
                fill(0xffedca,.86-depth*.4);
            }
        }
        fringe(foot,4.6-2.4*depth,blend(side,ground,.28),blend(ground,face,.39),.9);
    }
    void plant(Scene& scene,const char* groundName,Marker stone,StonePaint paint,const Air& air){
        stone.validate();
        auto a=stone.shoulder,d=stone.corner,left=stone.contact.left,r=stone.contact.right;
        double top=std::min({a.y,d.y,stone.crest.y});
        Point reach=paint.cast*(stone.contact.surface(stone.footSeam)-stone.crest.y);
        Bounds box{{std::min(a.x,left.x)+std::min(reach.x,0.)-22,top-10},
                   {std::max(r.x,d.x)+std::max(reach.x,0.)+22,std::max(left.y,r.y)+reach.y+13}};
        scene.add({stone.name,Material::stone,0,Relation::planted,groundName},box,
                  [stone,paint,air,canvas=c,unlit=flat](const Exposure& e){
            auto fog=[&](Color col){return e.colour(col,air);};
            Mason(canvas,unlit).standing(stone,{fog(paint.face),fog(paint.side),fog(paint.ground),paint.cast},e.object.distance);
        });
    }
};
} // namespace playphraseme::depth
