#pragma once
#include "../films/skeleton-dance/units/depth/scene.hpp"
#include "../films/skeleton-dance/units/depth/turf.hpp"
#include <memory>

// The scene owns the drawing and its order. A still plane can be exposed
// again at a new camera position without sampling a previous frame.
namespace playphraseme::relief {
using depth::Air;
using depth::Camera;
using depth::Exposure;
using depth::Material;
using depth::Object;
using depth::Relation;

struct Area {
    int left,top,right,bottom;
    int width()const{return right-left;}
    int height()const{return bottom-top;}
    depth::Bounds bounds()const{
        return {{double(left),double(top)},{double(right),double(bottom)}};
    }
};
inline constexpr Area field{0,0,488,360};
inline constexpr int period=1973;
inline int density(cairo_t* c){
    double x=1.,y=0.;cairo_user_to_device_distance(c,&x,&y);
    int d=int(std::lround(std::hypot(x,y)));
    if(d<1||d>6||std::abs(d-std::hypot(x,y))>1.e-6)
        throw std::invalid_argument("Use an integral drawing scale between 1 and 6");
    return d;
}

// Each strip reads the original premultiplied colour and coverage, with
// a complete border for both kernels. Never let the preceding strip
// become the input to a later one. This bounds storage on the long roll.
inline void scatter(Sheet& layer,double radius,double fraction){
    using Kernel=depth::Distance;
    if(radius<.07)return;
    const int w=layer.width,h=layer.height;
    const int reach=2+int(std::ceil(radius*.79)+std::ceil(radius)+
                          std::ceil(radius*2.39)+std::ceil(radius*2.04));
    const auto stride=cairo_image_surface_get_stride(layer.surface);
    auto dest=layer.data();
    const std::vector<unsigned char> base(dest,dest+size_t(stride)*h);
    const float air=float(fraction);
    Kernel::Field a,tmp,fine;
    for(int start=0;start<h;start+=96){
        int end=std::min(start+96,h),top=std::max(0,start-reach);
        int rows=std::min(h,end+reach)-top;
        a.resize(w*rows);tmp.resize(a.size());
        for(int j=0;j<rows;++j){
            auto p=base.data()+stride*(j+top);
            for(int i=0;i<w;++i,p+=4)
                a[j*w+i]={float(p[0]),float(p[1]),float(p[2]),float(p[3])};
        }
        Kernel::spread(a,tmp,w,rows,radius*.79);
        Kernel::spread(a,tmp,w,rows,radius);
        fine=a;
        if(air>0){
            Kernel::spread(a,tmp,w,rows,radius*2.39);
            Kernel::spread(a,tmp,w,rows,radius*2.04);
        }
        auto sample=[](float v,int limit){
            return static_cast<unsigned char>(std::clamp(int(v+.5f),0,limit));
        };
        for(int j=start;j<end;++j){
            auto p=dest+stride*j;
            for(int i=0;i<w;++i,p+=4){
                int k=(j-top)*w+i;
                auto s=fine[k]*(1.f-air)+a[k]*air;
                p[3]=sample(s.a,255);
                p[0]=sample(s.b,p[3]);p[1]=sample(s.g,p[3]);p[2]=sample(s.r,p[3]);
            }
        }
    }
    cairo_surface_mark_dirty(layer.surface);
}

class Plane {
    Area area;
    int scale;
    bool repeated;
    Sheet surface;
public:
    Plane(Area rect,int d,bool roll):area(rect),scale(d),repeated(roll),
        surface(rect.width()*d,rect.height()*d){
        cairo_scale(surface.ctx,d,d);
        cairo_translate(surface.ctx,-rect.left,-rect.top);
    }
    Sheet& page(){return surface;}
    void illuminate(const Air& air,const Exposure& e,double tint){
        surface.check();
        if(tint>0){
            Layer save(surface.ctx);
            cairo_set_operator(surface.ctx,CAIRO_OPERATOR_ATOP);
            Brush(surface.ctx).paint(air.colour,(1.-e.transmission)*tint);
        }
        scatter(surface,e.blur*scale,air.scatter*e.object.distance);
    }
    void put(cairo_t* target,Point origin,double shift)const{
        Layer keep(target);
        // Repeat only in x. The extra wood beyond the seam is part of
        // the same roll, giving the reconstruction filter a real neighbour.
        auto copy=[&](double x){
            Layer one(target);
            if(repeated){
                cairo_set_antialias(target,CAIRO_ANTIALIAS_NONE);
                cairo_rectangle(target,x,area.top+origin.y,period,area.height());
                cairo_clip(target);
            }
            cairo_translate(target,x+area.left,origin.y+area.top);
            cairo_scale(target,1./scale,1./scale);
            cairo_set_source_surface(target,surface.surface,0,0);
            auto p=cairo_get_source(target);
            cairo_pattern_set_filter(p,CAIRO_FILTER_BILINEAR);
            if(!repeated&&area.width()==488&&area.height()==360)
                cairo_pattern_set_extend(p,CAIRO_EXTEND_PAD);
            cairo_paint(target);
        };
        double x=shift-origin.x;
        if(!repeated)copy(x);
        else {
            x-=period*std::ceil(x/period);
            copy(x);
            if(x+period<488.)copy(x+period);
        }
    }
};

// An ordered registry of real surfaces. Planted and carried parts
// inherit their support's distance. An independent mist never sees ink
// of a nearer layer. A single camera can expose the whole plate or one
// named part, including an arbitrary cold start.
class Stack {
    int scale;
    Air air;
    depth::Scene order;
    std::vector<std::unique_ptr<Plane>> planes;
    cairo_t* target=nullptr;
    Point origin{};
    Camera eye{};
    double lift=0.;
public:
    Stack(int density,Air weather):scale(density),air(weather),order({},weather){}
    Stack(const Stack&)=delete;
    Stack& operator=(const Stack&)=delete;
    void support(const char* name,double z){
        order.add({name,Material::soil,z},field.bounds(),[](const Exposure&){});
    }
    template<class F>
    void add(Object part,Area area,double tint,F paint,bool roll=false){
        if(area.width()<=0||area.height()<=0||area.width()>period+64||area.height()>480||
           (roll&&(area.left>=0||area.right<=period))||!(tint>=0&&tint<=1))
            throw std::invalid_argument("Invalid depth plane");
        auto holder=std::make_unique<Plane>(area,scale,roll);
        auto p=holder.get();
        order.add(part,area.bounds(),[this,p](const Exposure& e){
            auto pos=origin;
            pos.y+=lift*(e.object.distance-eye.focus);
            p->put(target,pos,eye.offset(e.object.distance));
        });
        paint(p->page());
        p->illuminate(air,order.at(part.name),tint);
        planes.push_back(std::move(holder));
    }
    const Exposure& at(const char* name)const{return order.at(name);}
    void expose(cairo_t* c,Camera projection={},Point position={},
                double vertical=0.,std::string_view only={}){
        if(!std::isfinite(vertical)||std::abs(vertical)>3.||!std::isfinite(projection.travel)||std::abs(projection.travel)>6 ||
           !(projection.focus>=0.&&projection.focus<=1.))
            throw std::invalid_argument("Wrong camera displacement");
        target=c;origin=position;eye=projection;lift=vertical;
        // The optics were evaluated once on each separate painted surface.
        order.draw(c,true,only);
        target=nullptr;
    }
};
inline void clear(Sheet& frame){
    Layer restore(frame.ctx);
    cairo_set_operator(frame.ctx,CAIRO_OPERATOR_CLEAR);
    cairo_paint(frame.ctx);
}
inline void place(cairo_t* c,const Sheet& layer,double offset=0.){
    Layer keep(c);
    cairo_translate(c,offset,0);
    cairo_scale(c,488./layer.width,360./layer.height);
    cairo_set_source_surface(c,layer.surface,0.,0.);
    auto p=cairo_get_source(c);
    cairo_pattern_set_extend(p,CAIRO_EXTEND_PAD);
    cairo_pattern_set_filter(p,CAIRO_FILTER_BILINEAR);
    cairo_paint(c);
}
} // namespace playphraseme::relief
