#pragma once
// Geometry and palette tools for hand-animated sets. All public coordinates
// are on the drawing plane. The target's device transform is applied once.
#include "../core/drawing.hpp"
#include <array>
#include <stdexcept>
#include <vector>
#include <initializer_list>
#include <utility>

namespace playphraseme {
using namespace kvakva;
struct Point { double x, y; };
inline Point operator+(Point a, Point b) { return {a.x+b.x,a.y+b.y}; }
inline Point operator-(Point a, Point b) { return {a.x-b.x,a.y-b.y}; }
inline Point operator*(Point a, double s) { return {a.x*s,a.y*s}; }
inline Point mix(Point a, Point b, double t) { return a+(b-a)*t; }
inline Point normal(Point v) {
    const double f=1./std::max(.00001,std::hypot(v.x,v.y));
    return {-v.y*f,v.x*f};
}
inline Color blend(Color a, Color b, double u) {
    Color x=0;
    for (int k: {16,8,0}) x|=Color(std::lround(lerp((a>>k)&255,(b>>k)&255,unit(u))))<<k;
    return x;
}

struct Key { double t, value; };
inline double tangent(Key a, Key b, Key c) {
    double l=(b.value-a.value)/(b.t-a.t), r=(c.value-b.value)/(c.t-b.t);
    // Preserve holds and extrema. A foot never overshoots a planted contact.
    return l*r>0 ? 2*l*r/(l+r) : 0.;
}
inline double track(double time, std::initializer_list<Key> keys) {
    if(keys.size()==0)throw std::invalid_argument("Empty channel");
    auto a=keys.begin(), end=keys.end();
    if(time<=a->t) return a->value;
    while(a+1!=end && (a+1)->t<=time) ++a;
    if(a+1==end)return a->value;
    const auto b=a+1;
    const double span=b->t-a->t, u=(time-a->t)/span;
    double l=a==keys.begin()?0:tangent(a[-1],*a,*b);
    double r=b+1==end?0:tangent(*a,*b,b[1]);
    return lerp(a->value,b->value,ease(u))+span*u*(1-u)*(l*(1-u)-r*u);
}
struct Mark { double t,x,y; };
inline Point motion(double t,std::initializer_list<Mark> marks) {
    if(!marks.size())throw std::invalid_argument("Empty point channel");
    auto a=marks.begin(),end=marks.end();
    if(t<=a->t)return {a->x,a->y};
    while(a+1!=end && (a+1)->t<=t)++a;
    if(a+1==end)return {a->x,a->y};
    auto channel=[&](double Mark::*v){
        auto key=[&](int i){return Key{a[i].t,a[i].*v};};
        double span=a[1].t-a[0].t,u=(t-a[0].t)/span;
        double l=a==marks.begin()?0:tangent(key(-1),key(0),key(1));
        double r=a+2==end?0:tangent(key(0),key(1),key(2));
        return lerp(a[0].*v,a[1].*v,ease(u))+span*u*(1-u)*(l*(1-u)-r*u);
    };
    return {channel(&Mark::x),channel(&Mark::y)};
}

struct Random {
    uint32_t state;
    double next() {
        state^=state<<13;state^=state>>17;state^=state<<5;
        return state*(1./4294967296.);
    }
    double between(double a,double b){return lerp(a,b,next());}
};

struct Sheet {
    cairo_surface_t *surface;
    cairo_t *ctx;
    int width,height;
    Sheet(int w,int h):width(w),height(h) {
        surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h);
        ctx=cairo_create(surface);
        check();
    }
    Sheet(const Sheet&)=delete;
    ~Sheet(){cairo_destroy(ctx);cairo_surface_destroy(surface);}
    void check() const {
        if(cairo_status(ctx)||cairo_surface_status(surface))throw std::runtime_error("Cairo failed");
    }
    unsigned char *data() {
        check();cairo_surface_flush(surface);
        return cairo_image_surface_get_data(surface);
    }
    void copy(const Sheet& other) {
        Layer keep(ctx);
        cairo_identity_matrix(ctx);
        cairo_set_operator(ctx,CAIRO_OPERATOR_SOURCE);
        cairo_set_source_surface(ctx,other.surface,0,0);
        cairo_paint(ctx);
    }
};

struct Brush: Drawing {
    using Drawing::Drawing;
    void m(Point a){move(a.x,a.y);}
    void l(Point a){line(a.x,a.y);}
    void b(Point a,Point d,Point e){curve(a.x,a.y,d.x,d.y,e.x,e.y);}
    void poly(std::initializer_list<Point> v){
        auto p=v.begin();m(*p++);while(p!=v.end())l(*p++);close();
    }
    void lineTo(Point a,Point b,double weight,Color col,double opacity=1) {
        m(a);l(b);stroke(weight,col,opacity);
    }
    void round(Point a,double r,Color col,double opacity=1) {dot(a.x,a.y,r,col,opacity);}
    void fillEdge(Color col,double width,Color lineCol,double opacity=1) {
        color(col,opacity);cairo_fill_preserve(c);stroke(width,lineCol);
    }
    void fillEdge(const Gradient& gradient,double width,Color lineCol) {
        cairo_set_source(c,gradient.p);cairo_fill_preserve(c);stroke(width,lineCol);
    }
    void lineWash(const Gradient& g,double width) {
        cairo_set_source(c,g.p);cairo_set_line_width(c,width);cairo_stroke(c);
    }
    // Smooth tapered cubic. r0..r3 are half widths along the same Bezier.
    void band(Point a,Point p,Point q,Point z,double r0,double r1,double r2,double r3,int n=22) {
        std::array<Point,49> side;
        n=std::clamp(n,2,48);
        for(int j=0;j<=n;++j) {
            double t=double(j)/n,s=1.-t;
            double k0=s*s*s,k1=3*s*s*t,k2=3*s*t*t,k3=t*t*t;
            Point v=a*k0+p*k1+q*k2+z*k3;
            Point e=normal((p-a)*(s*s)+(q-p)*(2*s*t)+(z-q)*(t*t));
            Point d=e*(k0*r0+k1*r1+k2*r2+k3*r3);
            if(!j)m(v+d);else l(v+d);
            side[j]=v-d;
        }
        for(int j=n;j>=0;--j) l(side[j]);
        close();
    }
    void blade(Point a,Point p,Point z,double w,Color col,double opacity=1) {
        m(a);b(p,p,z);b(p+Point{w,0},p+Point{w,0},a);fill(col,opacity);
    }
    void halo(Point at,double rx,double ry,Color col,double alpha) {
        Layer keep(c);shift(at.x,at.y);scale(rx,ry);
        Gradient g(0,0,1);g.at(0,col,alpha);g.at(.38,col,.59*alpha);
        g.at(.76,col,.12*alpha);g.at(1,col,0);oval(0,0,1,1);fill(g);
    }
    // At large print sizes, evaluate a continuous falloff along the incident
    // light ray. Each opaque pixel attenuates the light reaching the next row.
    // An opening restores full illumination behind the occluder. Only this
    // actor's coverage participates. The sky is never read or softened.
    bool innerLight(cairo_pattern_t* mask,Point ray,Color pigment,double strength) {
        cairo_user_to_device_distance(c,&ray.x,&ray.y);
        if(std::abs(ray.y)<=2.5||std::abs(ray.x)>std::abs(ray.y))return false;
        cairo_surface_t* surface=nullptr;
        if(cairo_pattern_get_surface(mask,&surface)!=CAIRO_STATUS_SUCCESS ||
            cairo_surface_get_type(surface)!=CAIRO_SURFACE_TYPE_IMAGE ||
            cairo_image_surface_get_format(surface)!=CAIRO_FORMAT_A8)return false;
        cairo_surface_flush(surface);
        const int stride=cairo_image_surface_get_stride(surface);
        const int w=cairo_image_surface_get_width(surface),h=cairo_image_surface_get_height(surface);
        auto data=cairo_image_surface_get_data(surface);
        const double step=1./std::abs(ray.y);
        const double horizontal=std::abs(ray.x)*step;
        const double near=std::exp(-step/.67),far=std::exp(-step/2.24);
        const int dx=ray.x>0?-1:1;
        std::vector<Point> above(w+2,Point{1.,1.}),row(above);
        for(int y=0;y<h;++y){
            auto b=data+stride*(ray.y>0?y:h-1-y);
            // A continuing surface at the camera edge has no interior rim.
            // Extend the last real sample when a light ray leaves the frame.
            above[0]=above[1];above[w+1]=above[w];
            for(int x=1;x<=w;++x){
                if(!b[x-1]){row[x]={1.,1.};continue;}
                const Point light=mix(above[x],above[x+dx],horizontal);
                const double coverage=b[x-1]/255.;
                row[x]={1.-coverage+coverage*light.x*near,1.-coverage+coverage*light.y*far};
                b[x-1]=std::uint8_t(b[x-1]*(.364*light.x+.15*light.y)+.5);
            }
            above.swap(row);
        }
        cairo_surface_mark_dirty(surface);
        color(pigment,strength);cairo_mask(c,mask);
        return true;
    }
    // Produce one continuous silhouette from all the pieces. A directional
    // inset is the part of the mask exposed by a small move away from light.
    template<class F> void silhouette(F paths, const Gradient& field,Point fromLight,
                                     Color glint,double strength) {
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        paths();
        auto mask=cairo_pop_group(c);
        cairo_set_source(c,field.p);cairo_mask(c,mask);
        if(strength>0 && !innerLight(mask,fromLight,glint,strength)) {
            for(auto [w,weight] : {std::pair<double,double>{3.2,.085},{1.55,.17},{.52,.35}}) {
                cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
                color(0xffffff);cairo_mask(c,mask);
                cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
                cairo_translate(c,fromLight.x*w,fromLight.y*w);
                cairo_pattern_set_extend(mask,CAIRO_EXTEND_PAD);
                cairo_mask(c,mask);
                auto edge=cairo_pop_group(c);
                color(glint,weight*strength);
                cairo_mask(c,edge);
                cairo_pattern_destroy(edge);
            }
        }
        cairo_pattern_destroy(mask);
    }
};
} // namespace playphraseme
