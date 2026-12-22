#pragma once

// The caller supplies a fresh native drawing. No historical pixels, masks
// or previous images enter this pass. Positions are in camera units.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <vector>
#include "clock.hpp"
#include "scene.hpp"

namespace playphraseme::colour {

enum class Set { paper,moon,chapel,howl,cats,solo,returning,yard,marker,path,
                 procession,strikes,portrait,fiddle,split,dawn,home };
struct Section {
    int first;
    Set set;
    float horizon,sky,stone,lawn,light;
};
struct Pool { float x,y,w,h,lift; };

#include "palette.hpp"

inline float bound(float x) { return std::min(1.f,std::max(0.f,x)); }
inline float soft(float a,float b,float x) {
    float t=bound((x-a)/(b-a));
    return t*t*(3.f-2.f*t);
}
inline float spot(float x,float y,float cx,float cy,float w,float h) {
    float u=(x-cx)/w,v=(y-cy)/h;
    return soft(1.35f,0.f,u*u+v*v);
}

struct RGB {
    float r,g,b;
    RGB operator+(RGB c)const {return {r+c.r,g+c.g,b+c.b};}
    RGB operator-(RGB c)const {return {r-c.r,g-c.g,b-c.b};}
    RGB operator*(float k)const {return {r*k,g*k,b*k};}
};
inline RGB rgb(uint32_t c) {
    return {float((c>>16)&255),float((c>>8)&255),float(c&255)};
}
inline RGB mix(RGB a,RGB b,float t) {return a+(b-a)*t;}

// Preserve fractional light between stops, including after the second
// interpolation between ground and reflected light.
struct Ramp {
    std::array<RGB,257> table{};
    explicit Ramp(const std::array<unsigned,levels.size()>& values) {
        for(size_t i=1;i<levels.size();++i){
            int a=levels[i-1],b=levels[i];
            for(int j=a;j<=b;++j)
                table[j]=mix(rgb(values[i-1]),rgb(values[i]),float(j-a)/(b-a));
        }
        table[256]=table[255];
    }
    RGB operator()(float v)const {
        v=std::clamp(v,0.f,255.f);
        int i=int(v);
        return mix(table[i],table[i+1],v-i);
    }
};

// A low-frequency field contains illumination only. No boundary, mark
// or coverage from the film is interpolated here.
struct Light {
    float earth=0,rock=0,moon=0,lift=0,shade=1,warm=0,disc=0;
    Light operator+(Light q)const {
        return {earth+q.earth,rock+q.rock,moon+q.moon,lift+q.lift,shade+q.shade,
                warm+q.warm,disc+q.disc};
    }
    Light operator*(float t)const {
        return {earth*t,rock*t,moon*t,lift*t,shade*t,warm*t,disc*t};
    }
};

struct Disc {
    double x=0,y=0,radius=0,exposure=0;
    bool moved(const Disc& other)const{
        return x!=other.x||y!=other.y||radius!=other.radius;
    }
};

inline Light lighting(const Section& s,float x,float y,float panX,float panY,float pose,Disc disc) {
    Light v;
    const float groundY=y-panY;
    auto lunar=[&](float u,float r,float radius){
        float a=(x-u)/radius,b=(y-r)/radius;
        v.moon=soft(1.38f,.95f,a*a+b*b);
        v.disc=std::clamp(-10.f-10.f*b-8.f*(a*a+b*b),-22.f,5.f);
    };
    switch(s.set){
        case Set::paper:case Set::dawn:return v;
        case Set::moon:
            if(disc.radius>0)lunar(disc.x,disc.y,disc.radius);
            else if(pose<561.f){
                // Follow the opening of the field of view. As the owl
                // shrinks its pupil highlights must stay distinct.
                float t=soft(526,561,pose);
                lunar(247,89+110*t,520-379*t);
                v.moon*=soft(524,544,pose);
            }else lunar(247,199,141);
            break;
        case Set::returning:
            lunar(244,205,126);
            // After the burst, keep the light body in front of the disc.
            if(pose>3344.f)v.moon*=1.f-.86f*spot(x,y,243,220,48,95);
            break;
        case Set::howl:lunar(295,155,135);break;
        case Set::chapel:{
            lunar(306,79,59);
            float facade=soft(235,296,x)*soft(64,138,y)*soft(261,212,y);
            float roof=soft(317,364,x)*soft(64,100,y)*soft(184,147,y);
            v.rock=std::max(facade,roof);
            v.earth=soft(171,236,y)*(1.f-.90f*v.rock);
            v.lift=46*spot(x,y,184,239,154,48)+18*spot(x,y,354,283,105,50);
            v.shade=1.f-.37f*soft(249,347,y)-.20f*roof;
            // Backlit mist between the split rails and the horizon.
            v.warm=soft(152,194,y)*soft(245,215,y);
            break;
        }
        case Set::cats:{
            lunar(443,72,74);
            // Keep cool reflections on the sides of the three foreground
            // stones. The sky remains continuous through both cats.
            float contact=soft(161,215,y)*soft(308,269,y);
            v.rock=contact*std::max({spot(x,y,135,245,79,101),
                spot(x,y,239,245,81,101),spot(x,y,358,245,76,101)});
            v.earth=soft(171,228,y)*(1.f-v.rock);
            v.shade=1.f-.21f*contact-.14f*soft(239,315,y);
            // One continuous patch of sky behind bodies, whiskers and
            // the gaps between feet. Keep the dark foreground beneath it.
            v.warm=soft(12,70,y)*soft(242,201,y);
            v.lift=22*spot(x,y,87,231,94,63)+15*spot(x,y,407,235,104,51);
            break;
        }
        default:{
            float world=x+panX;
            world-=1973.f*std::floor(world/1973.f);
            v.earth=soft(s.horizon-34,s.horizon+56,groundY);
            v.rock=soft(s.horizon-93,s.horizon-33,groundY)*
                   soft(s.horizon+65,s.horizon+4,groundY);
            for(auto p:pools) {
                float dx=std::abs(world-p.x);
                v.lift+=p.lift*spot(std::min(dx,1973.f-dx),groundY,0,p.y,p.w,p.h);
            }
            if(s.set==Set::strikes){
                v.lift=43*spot(x,y,153,239,207,117)+42*spot(x,y,258,196,83,49);
                v.warm=.75f*spot(x,y,266,192,119,51);
            }
            if(s.set==Set::marker){
                v.rock=std::max(v.rock,soft(135,183,x)*soft(325,275,x)*soft(92,190,y));
                v.lift*=.62f;
            }
            if(s.set==Set::yard){
                // The diving pose belongs to a wider view. This stone
                // ends at the roots and does not extend to the apron.
                const float marker=soft(200,211,x)*soft(268,258,x)*
                                   soft(90,102,y)*soft(170,158,y);
                v.rock=std::max(v.rock,marker);
                v.lift*=.62f;
            }
            if(s.set==Set::home) {
                float t=soft(7237,7587,pose);
                v.warm=(.38f+.52f*t)*soft(258,32,y);
                v.disc=.35f+.60f*t;
            }
            break;
        }
    }
    return v;
}

// Draw the performer again as coverage only. The colour transform
// can then distinguish identical original pigments in front of the moon
// and on the disc. The matte is local to one cue and never resampled.
class Coverage {
    std::unique_ptr<cairo_surface_t,decltype(&cairo_surface_destroy)> plane;
    std::unique_ptr<cairo_t,decltype(&cairo_destroy)> pencil;
public:
    explicit Coverage(const Sheet& sheet):
        plane(cairo_image_surface_create(CAIRO_FORMAT_A8,sheet.width,sheet.height),
              cairo_surface_destroy),pencil(cairo_create(plane.get()),cairo_destroy) {
        cairo_scale(pencil.get(),sheet.width/488.,sheet.height/360.);
    }
    cairo_t* context()const {return pencil.get();}
    const uint8_t* pixels()const {
        cairo_surface_flush(plane.get());
        if(cairo_status(pencil.get())||cairo_surface_status(plane.get()))
            throw std::runtime_error("Incomplete actor coverage");
        return cairo_image_surface_get_data(plane.get());
    }
    int stride()const {return cairo_image_surface_get_stride(plane.get());}
    bool covers(const Sheet& frame)const{
        return cairo_image_surface_get_width(plane.get())==frame.width&&
               cairo_image_surface_get_height(plane.get())==frame.height;
    }
};

class Grade {
    Ramp sky{night},masonry{stone},grass{meadow},gold{moon},sun{sunrise};
    Sheet finish;
    // The witness is measured on the original ungraded drawing. It
    // catches a wrong book, lost exposure or changed player at print time.
    std::unique_ptr<FILE,decltype(&std::fclose)> witness{nullptr,std::fclose};
    static constexpr int columns=123,rows=91;
    std::array<Light,columns*rows> field{};
    float previousX=0,previousY=0,previousPose=-1;
    int start=-1;
    Disc previousDisc;

    RGB paint(RGB c,Light t,const Section& s) const {
        const float y=.2126f*c.r+.7152f*c.g+.0722f*c.b;
        const float life=soft(9,42,y);
        const float warm=soft(-2,18,c.g-c.b);
        float ivory=soft(122,181,y)*warm;
        float light=t.moon*soft(103,196,y)*soft(-4,13,c.g-c.b);
        float rock=t.rock;
        if(s.set==Set::chapel){
            // The lit clock and the opening under the bell can overlap
            // the moon. Solid plaster never receives the lunar pigment.
            ivory*=soft(199,244,y)*(1.f-rock);
            light*=soft(104,208,y)*(1.f-rock);
        }
        const float surface=t.earth*(1.f-.78f*rock);
        const float lawn=surface*(.39f+.61f*soft(-7,12,c.g-c.r));
        const float l=y*t.shade;
        RGB air=sky(l*s.sky);
        RGB plate=masonry(l*s.stone);
        RGB fieldColour=grass((l*s.lawn+t.lift*life*s.light));
        if(s.set==Set::strikes){
            fieldColour=mix(fieldColour,RGB{209,210,169},t.warm*soft(44,126,y));
        }
        RGB environment=mix(mix(air,plate,rock),fieldColour,lawn);
        if(s.set==Set::home){
            environment=mix(environment,sun(l*1.15f),t.warm);
            environment=environment+RGB{64,26,2}*(t.disc*surface*soft(27,122,y));
        }
        // A fraction of the local pigment and its fine gradients survives
        // in the new hue. A low-value silhouette stays substantially ink.
        RGB backdrop=mix(c,environment,.88f);
        RGB result=mix(c,backdrop,soft(4,27,y));
        if(s.set==Set::cats){
            float keep=t.warm*soft(15,35,y)*(.96f-.71f*soft(67,135,y));
            float luma=.2126f*result.r+.7152f*result.g+.0722f*result.b;
            result=result+RGB{.68f,1.066f,1.23f}*(keep*std::max(0.f,y-luma));
        }
        if(s.set==Set::chapel){
            // Equal-luma plaster and slate can contain opposing channel
            // slopes. Carry each pigment through its own continuous curve.
            auto hinge=[](float z){
                if(z<-16.f)return 0.f;
                return z>16.f?z:(z+16.f)*(z+16.f)/64.f;
            };
            RGB wall{4.f+.21f*c.r+.65f*hinge(c.r-114.f),
                     4.f+.34f*c.g+.40f*hinge(c.g-82.f),
                     4.f+.50f*c.b+.42f*hinge(c.b-76.f)};
            result=result+RGB{25,31,30}*(t.warm*soft(80,170,y));
            result=mix(result,wall,rock*soft(25,46,y)*(1.f-soft(200,236,y)));
        }
        result=mix(result,c,ivory);
        result=mix(result,mix(c,gold(y+t.disc),.93f),light);
        return result;
    }
    static uint32_t packed(RGB c,uint32_t src,int x,int y) {
        uint32_t k=uint32_t(x)*0x9e3779b9U+uint32_t(y)*0x85ebca6bU;
        k=(k^(k>>15))*0x7feb352dU;
        k^=k>>16;
        const float d=((k&1023)/1024.f-.5f)*1.56f;
        auto byte=[&](float a){return uint32_t(std::clamp(a+.5f+d,0.f,255.f));};
        return (src&0xff000000u)|(byte(c.r)<<16)|(byte(c.g)<<8)|byte(c.b);
    }
    void original(Sheet& frame) {
        if(!witness)return;
        int d=frame.height/90,w=frame.width;
        auto* data=frame.data();
        for(int top=0;top<frame.height;top+=d){
            std::array<uint32_t,122> line{};
            for(int y=top;y<top+d;++y){
                const auto* p=data+4*y*w;
                for(int j=0;j<122;++j){
                    uint32_t s=0;
                    for(int x=0;x<d;++x,p+=4)
                        s+=54u*p[2]+183u*p[1]+19u*p[0];
                    line[j]+=s;
                }
            }
            std::array<uint8_t,122> bytes{};
            for(int j=0;j<122;++j)
                bytes[j]=uint8_t(16.5+line[j]*(219./(255.*256.*d*d)));
            if(std::fwrite(bytes.data(),1,bytes.size(),witness.get())!=bytes.size())
                throw std::runtime_error("Cannot save drawing witness");
        }
    }
    static void overlay(Sheet& plate,const Sheet& front){
        Layer restore(plate.ctx);
        cairo_identity_matrix(plate.ctx);
        cairo_set_source_surface(plate.ctx,front.surface,0,0);
        cairo_paint(plate.ctx);
        plate.check();
    }
public:
    explicit Grade(int h):finish(h*61/45,h){
        if(h<=0||h%90)throw std::runtime_error("Expected a multiple of the 90-row witness");
        if(const char* file=std::getenv("PLAYPHRASEME_UNGRADED")){
            witness.reset(std::fopen(file,"wbx"));
            if(!witness)throw std::runtime_error("Choose a fresh drawing witness");
        }
    }
    Sheet& expose(Sheet& source,const Cue& cue,Point camera,
                  const Coverage* actor=nullptr) {
        if(source.width!=finish.width||source.height!=finish.height||
           (actor&&!actor->covers(source)))
            throw std::runtime_error("Unregistered source or actor coverage");
        original(source);
        return illuminate(source,cue,camera,actor,nullptr,{});
    }
    Sheet& layers(Sheet& plate,Sheet& front,const Cue& cue,
                  const Coverage* walls=nullptr,Disc disc={}){
        if(plate.width!=finish.width||plate.height!=finish.height||
           front.width!=finish.width||front.height!=finish.height||
           (walls&&!walls->covers(plate)))
            throw std::runtime_error("Unregistered foreground");
        // The flashes before the owl comes into view are exposures in
        // their own right. Leave both the dark and light holds intact.
        const bool hold=disc.radius>0&&disc.exposure<=512.;
        if(witness||hold){
            finish.copy(plate);
            overlay(finish,front);
            original(finish);
            if(hold)return finish;
        }
        auto& result=illuminate(plate,cue,{0,0},nullptr,walls,disc);
        if(&result==&plate)finish.copy(plate);
        overlay(finish,front);
        return finish;
    }
private:
    Sheet& illuminate(Sheet& source,const Cue& cue,Point camera,
                      const Coverage* actor,const Coverage* walls,Disc disc) {
        if(source.width%122||source.height%90||source.width/122!=source.height/90)
            throw std::runtime_error("Colour pass requires the registered 61:45 field");
        auto step=std::upper_bound(sections.begin(),sections.end(),cue.drawing,
            [](int f,const Section& s){return f<s.first;});
        if(step==sections.begin())throw std::runtime_error("No colour section");
        auto s=*--step;
        if(s.set==Set::paper||s.set==Set::dawn)return source;
        // The solo survey gives paper translation from its zero at
        // 1350. The later roll already gives the left camera position.
        const float panX=float(s.set==Set::solo?1350.-camera.x:camera.x);
        const float panY=float(camera.y);
        float time=(s.set==Set::home||s.set==Set::returning||
                    (s.set==Set::moon&&disc.radius<=0&&cue.drawing<562))?float(cue.pose()):0.f;
        if(start!=s.first||panX!=previousX||panY!=previousY||time!=previousPose||
           disc.moved(previousDisc)){
            for(int y=0;y<rows;++y)for(int x=0;x<columns;++x)
                field[y*columns+x]=lighting(s,4*x,4*y,panX,panY,float(cue.pose()),disc);
            previousDisc=disc;
            start=s.first;previousX=panX;previousY=panY;previousPose=time;
        }
        const int h=source.height,d=h/90;
        const uint32_t* in=reinterpret_cast<uint32_t*>(source.data());
        uint32_t* out=reinterpret_cast<uint32_t*>(finish.data());
        const auto* mask=actor?actor->pixels():nullptr;
        const int stride=actor?actor->stride():0;
        const auto* church=walls?walls->pixels():nullptr;
        const int pitch=walls?walls->stride():0;
        for(int y=0;y<h;++y){
            const Light* line=field.data()+(y/d)*columns;
            float f=(y%d+.5f)/d;
            auto at=[&](int j){return line[j]*(1-f)+line[columns+j]*f;};
            Light a=at(0);
            for(int j=0;j<columns-1;++j){
                Light b=at(j+1);
                for(int x=j*d;x<(j+1)*d;++x){
                    float u=(x-j*d+.5f)/d;
                    auto pos=a*(1-u)+b*u;
                    if(mask)pos.moon*=1.f-mask[stride*y+x]/255.f;
                    if(church)pos.rock=church[pitch*y+x]/255.f;
                    auto pixel=*in++;
                    // Preserve photographic black and the darkest ink
                    // exactly, without introducing texture inside a hold.
                    *out++=(pixel&0x00f8f8f8u)==0?pixel:packed(paint(rgb(pixel),pos,s),pixel,x,y);
                }
                a=b;
            }
        }
        cairo_surface_mark_dirty(finish.surface);
        return finish;
    }
};

} // namespace playphraseme::colour
