#pragma once
#include "scene.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace over_the_head::turn {
using namespace playphraseme;

// All coordinates below are light centres in the original camera.
// The reflected light belongs to a dancer, even as another dancer
// passes the same mark on the lawn.
struct Lamps {
    double entering, leaving;
    std::array<Point,4> heads{};
    Point high{}, low{}, chest{}, inverted{};
    explicit Lamps(int frame)
        :entering(1.-range(frame,11496.,11529.)),leaving(range(frame,12168.,12196.)) {
        if (entering) {
            double t=frame-11496;
            heads[0]=motion(t,{{0,99,78},{4,77,90},{10,48,124},{16,26,101},
                               {22,3,89},{27,-25,109},{33,-62,133}});
            heads[1]=motion(t,{{0,180,86},{4,176,94},{10,171,117},{16,163,91},
                               {21,158,81},{26,148,97},{33,144,128}});
            heads[2]=motion(t,{{0,304,81},{4,308,92},{10,310,116},{16,316,93},
                               {21,324,85},{26,328,100},{33,329,128}});
            heads[3]=motion(t,{{0,378,90},{4,396,100},{10,426,124},{16,444,98},
                               {21,468,89},{26,493,104},{33,533,134}});
        }
        if (leaving) {
            double t=frame-12168;
            high=motion(t,{{0,358,130},{6,337,89},{10,310,73},{15,293,92},
                           {19,285,96},{24,277,72},{29,272,41}});
            low=motion(t,{{0,211,317},{8,210,319},{12,208,327},{17,207,320},
                          {22,208,308},{27,207,282},{29,206,264}});
            chest=motion(t,{{0,375,172},{6,352,144},{10,326,117},{15,305,131},
                            {19,302,143},{24,300,117},{29,300,85}});
            inverted=motion(t,{{0,205,264},{10,204,273},{17,203,266},
                               {22,203,246},{27,200,226},{29,202,207}});
        }
    }
};

struct Pigment { double b,g,r; };
inline Pigment tint(unsigned c){
    return {double(c&255),double((c>>8)&255),double(c>>16)};
}
inline Pigment between(Pigment a,Pigment b,double u){
    return {lerp(a.b,b.b,u),lerp(a.g,b.g,u),lerp(a.r,b.r,u)};
}
struct Stop { double at; unsigned rgb; };

inline Pigment wash(double u,const std::array<Stop,6>& stops){
    for(unsigned j=1;j<stops.size();++j)if(u<=stops[j].at){
        auto a=stops[j-1],b=stops[j];
        return between(tint(a.rgb),tint(b.rgb),(u-a.at)/(b.at-a.at));
    }
    return tint(stops.back().rgb);
}
inline double lengthSquared(Point p){return p.x*p.x+p.y*p.y;}

// The incoming close light has a narrow peak on each forehead. Below
// the mouth the same surface turns away from the moon. Follow the turn
// of the four bodies until only the two partners remain.
inline Pigment ring(Point p,const Lamps& lamps,double occlusion){
    double d=213.*213.;
    for(Point centre:lamps.heads)
        d=std::min(d,lengthSquared(p-centre+Point{5.,10.}));
    Pigment paint=wash(std::sqrt(d)/213.,{{{0,0xfffae3},{.13,0xfff0ce},{.21,0xf2dbb5},
                                           {.43,0xf9e6c2},{.74,0xe7d2ac},{1.,0xddc99f}}});
    // At the width of a finger the light from the sides keeps a
    // half tone on the exposed sliver, even under a nearby elbow.
    return between(paint,tint(0x695777),.86*occlusion/(1.+1.25*occlusion));
}

inline Pigment pairLight(Point p,const Lamps& lamps,double roll){
    auto pool=[&](Point centre,double r){
        double weight=unit(1.-lengthSquared(p-centre)/(r*r));
        return weight*weight;
    };
    double sky=pool(lamps.high-Point{6,8},31)+pool(lamps.low-Point{6,8},31);
    double reflection=pool(lamps.chest-Point{8,11},47)+pool(lamps.inverted-Point{8,11},47);
    double u=unit(.65-.19*p.y/360.+.49*sky+.10*reflection+.24*roll);
    auto base=between(tint(0xddc99f),tint(0xfff0ce),unit(u/.7));
    return between(base,tint(0xfff6d2),range(u,.65,1.));
}

// A repeatable fraction of one level at the last rounding step only.
inline double rounding(unsigned x,unsigned y){
    uint32_t z=x*0x761c395du ^ y*0x4cced827u;
    z=(z^(z>>16))*0x7feb352du;
    z=(z^(z>>15))*0x846ca68bu;
    return (z>>16)/65536.-.5;
}

inline void light(cairo_t* c,int frame){
    // Take the exact even-odd fill once. Its exterior stroke has
    // already been drawn. Never sample the set through a rib or digit.
    auto surface=cairo_get_target(c);
    const int w=cairo_image_surface_get_width(surface),h=cairo_image_surface_get_height(surface);
    const double scale=h/360.;
    double l,t,r,b;
    cairo_path_extents(c,&l,&t,&r,&b);
    int x0=std::max(0,int(l*scale)-2),y0=std::max(0,int(t*scale)-2);
    int x1=std::min(w,int(r*scale)+2),y1=std::min(h,int(b*scale)+2);
    cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
    cairo_set_source_rgba(c,1.,1.,1.,1.);
    cairo_fill(c);
    cairo_pattern_t* paint=cairo_pop_group(c);
    cairo_surface_t* matte=nullptr;
    if(cairo_pattern_get_surface(paint,&matte)!=CAIRO_STATUS_SUCCESS ||
       cairo_image_surface_get_format(matte)!=CAIRO_FORMAT_A8 ||
       cairo_image_surface_get_width(matte)!=w || cairo_image_surface_get_height(matte)!=h){
        cairo_pattern_destroy(paint);
        throw std::runtime_error("Cannot isolate the turning ivory");
    }
    cairo_surface_flush(matte);cairo_surface_flush(surface);
    const auto mask=cairo_image_surface_get_data(matte);
    auto dest=cairo_image_surface_get_data(surface);
    const int stride=cairo_image_surface_get_stride(matte),pitch=cairo_image_surface_get_stride(surface);
    Lamps lamps(frame);
    int radius=std::max(2,int(std::round(scale*2.)));
    std::vector<double> weights(radius+1);
    double total=0.;
    for(int i=1;i<=radius;++i){
        weights[i]=std::sin(pi*i/(radius+1));
        total+=weights[i];
    }
    for(double& a:weights)a/=total*255.;
    const double horizontal=.55/1.35;
    const double shortFall=std::exp(-1./(1.35*scale*.67)),longFall=std::exp(-1./(1.35*scale*2.24));
    std::vector<Point> below(w+1,{1.,1.}),now(below);
    for(int y=y1-1;y>=y0;--y){
        auto row=mask+y*stride;
        if(lamps.entering)below[w]=below[w-1];
        for(int x=x0;x<x1;++x){
            if(!row[x]){
                if(lamps.entering)now[x]={1.,1.};
                continue;
            }
            double alpha=row[x]/255.;
            Point p{(x+.5)/scale,(y+.5)/scale};
            double occlusion=0.;
            if(lamps.entering){
                auto s=mix(below[x],below[x+1],horizontal);
                now[x]={1.-alpha+alpha*s.x*shortFall,1.-alpha+alpha*s.y*longFall};
                occlusion=.364*s.x+.15*s.y;
            }
            // Integrate the neighbours on both axes, across the
            // material boundary. Only the pigment inside this mask
            // changes. A thin shaft receives light from both sides.
            double roll=0.,covered=0.;
            for(int j=1;j<=radius;++j){
                double right=row[std::min(w-1,x+j)],left=row[std::max(0,x-j)];
                double top=mask[std::max(0,y-j)*stride+x],bottom=mask[std::min(h-1,y+j)*stride+x];
                roll+=weights[j]*(.38*(right-left)+.62*(bottom-top));
                covered+=weights[j]*(.38*(right+left)+.62*(bottom+top));
            }
            auto middle=wash(std::hypot(p.x-185.,p.y+56.)/446.,
                {{{0,0xfffae4},{.24,0xfff5da},{.47,0xffedc8},{.71,0xf9e3b9},{.89,0xecd5ad},{1,0xe1cda7}}});
            double edge=unit(1.-.5*covered-.18*roll);
            Pigment value=between(middle,tint(0x8a7080),.235*edge);
            if(lamps.entering)value=between(value,ring(p,lamps,occlusion),lamps.entering);
            if(lamps.leaving)value=between(value,pairLight(p,lamps,roll),lamps.leaving);
            double bias=.5+rounding(x,y);
            auto out=dest+y*pitch+x*4;
            auto compose=[&](int k,double v){
                out[k]=uint8_t(std::clamp(lerp(out[k],v,alpha)+bias,0.,255.));
            };
            compose(0,value.b);compose(1,value.g);compose(2,value.r);
        }
        if(lamps.entering)below.swap(now);
    }
    cairo_pattern_destroy(paint);
    cairo_surface_mark_dirty(surface);
}
} // namespace over_the_head::turn
