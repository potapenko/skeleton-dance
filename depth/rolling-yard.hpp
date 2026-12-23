#pragma once
#include "camera.hpp"
#include "../colour/marks.hpp"

// The actor includes the measured stage after this adapter has been
// declared. Its camera and the stride book check are inherited unchanged.
namespace playphraseme::relief {
struct Bed {
    Point a,b;
    int key;
};
// These are buried contacts on the common roll. The separate raised
// plinths at the obelisk, the broken shoulder and the recessed tablet
// retain their visible lip above their contact. None of the loose foreground bones is soil.
inline constexpr std::array<Bed,26> beds{{
    {{38,163},{64,161},32},{{103,150},{131,149},101},
    {{201,144},{231,139},177},{{279,150},{307,150},195},
    {{307,150},{320,158},201},{{359,180},{419,173},290},
    {{452,180},{500,178},394},{{905,155},{948,164},908},
    {{543,163},{565,160},403},{{600,144},{618,142},428},
    {{613,201},{623,205.5},571},{{623,205.8},{648,202},582},
    {{648,202},{659,196},593},{{688,164},{708,171},691},
    {{745,123},{764,123},853},{{823,124},{853,121},1009},
    {{1021,158},{1077,155},1093},{{1327,173},{1353,166},1204},
    {{1476,162},{1506,150},1393},{{1521,141},{1546,137},1427},
    {{1584,136},{1608,135},1551},{{1624,127},{1636,124},1654},
    {{1675,173},{1693,178},1937},{{1801,180},{1841,181},1973},
    {{1841,181},{1850,179},1991},{{1874,154},{1894,154},2017}
}};

inline void earthLine(cairo_t* c,double left){
    depth::Turf grass(c,false);
    for(const auto& block:beds){
        if(block.a.x>left+502||block.b.x<left-14)continue;
        const double h=block.a.y>170?6.3:4.4;
        depth::Foot root{block.a,block.b,h*.25,unsigned(block.key)};
        // Soil breaks into the stone in short, discontinuous tufts.
        // The step of the broken foot has three directions. It must
        // not acquire a single horizontal stroke at the upper corner.
        Layer keep(c);
        grass.contact(root,0x171c37,.61);
        Random growth{unsigned(block.key)};
        for(double x=block.a.x;x<block.b.x;x+=growth.between(1.5,4.6)){
            double high=growth.between(.34,.83)*h;
            double y=root.surface(x)+growth.between(-.47,1.32);
            grass.haze({x,y},growth.between(2.8,6.4),high,0x414863,.58);
            if(growth.next()<.54)
                grass.haze({x+.38,y+.43},2.9,high*.73,0x232942,.42);
        }
        grass.fringe(root,h,0x202340,0x858498,.81);
    }
}

// A pale stone in a weak veil needs more than eight bits of precision
// in the veil itself. Quantizing its three premultiplied channels and
// its alpha separately made the subsequent colour wash read stripes as
// changes of pigment. Interpolate the original stops on the stone.
inline void stoneAir(cairo_t* c){
    auto* stone=cairo_get_group_target(c);
    if(cairo_surface_get_type(stone)!=CAIRO_SURFACE_TYPE_IMAGE ||
       cairo_image_surface_get_format(stone)!=CAIRO_FORMAT_ARGB32)
        throw std::runtime_error("Expected an isolated stone layer");
    cairo_matrix_t transform;
    cairo_get_matrix(c,&transform);
    double ox,oy;
    cairo_surface_get_device_offset(stone,&ox,&oy);
    cairo_surface_flush(stone);
    auto* pixels=cairo_image_surface_get_data(stone);
    const int width=cairo_image_surface_get_width(stone);
    const int height=cairo_image_surface_get_height(stone);
    const int stride=cairo_image_surface_get_stride(stone);
    const int start=int(std::floor(.5-ox-transform.x0));
    for(int y=0;y<height;++y){
        const double pos=y+.5-oy-transform.y0;
        const float row=float(pos/transform.yy);
        if(row>=187.f)continue;
        const float t=std::max(0.f,(row-78.f)/109.f);
        const float a=std::min(1.f,t/.6f),b=std::max(0.f,(t-.6f)/.4f);
        const float opacity=.125f-.055f*a-.07f*b;
        const float red=162.f-29.f*a-3.f*b;
        const float green=166.f-30.f*a-4.f*b;
        const float blue=187.f-30.f*a-5.f*b;
        const unsigned j=unsigned(std::floor(pos)+480.);
        auto* s=pixels+y*stride;
        for(int x=0;x<width;++x,s+=4){
            if(!s[3])continue;
            // Sixteen neighbouring samples cover all rounding phases.
            // The seed is a position on the moving paper, never a frame
            // number. Share a threshold so rounding cannot tint a grey.
            const unsigned i=unsigned(start+x);
            unsigned h=(i/16)*0x5c5fa9a1u+(j/4)*0x84ca8f1du;
            h^=h>>16;h*=0x7feb352du;h^=h>>15;
            const float d=(((i*7+(j&3)*4+(h&15))&15)+.5f)/16.f;
            const float coverage=float(s[3])*(1.f/255.f);
            auto mix=[&](float fog,unsigned char base){
                float value=base+opacity*(fog*coverage-base);
                return static_cast<unsigned char>(std::clamp(int(value+d),0,int(s[3])));
            };
            s[0]=mix(blue,s[0]);s[1]=mix(green,s[1]);s[2]=mix(red,s[2]);
        }
    }
    cairo_surface_mark_dirty(stone);
}

class RollingYard {
    panorama::Set world;
#if !defined(PLAYPHRASEME_SOLO)
    procession::Pigment paper;
#endif
    Stack stands;
    std::unique_ptr<Sheet> held;
    Point previous{};
    double shift=0;
    int scale;
    using Lawn=panorama::Lawn;

    // Draw the survey at its native scale. The culling test in the
    // original painter asks for a 488-wide view. Use adjoining strips
    // with a generous margin and an exact common ownership line.
    template<class F>
    void onPaper(Sheet& plane,F paint){
        auto c=plane.ctx;
        for(int lap=-1;lap<=1;++lap){
            Layer repeat(c);
            cairo_translate(c,lap*period,0.);
            for(int start=0;start<period;start+=384){
                int end=std::min(period,start+384);
                if(lap<0&&end<period-12)continue;
                if(lap>0&&start>12)continue;
                Layer edge(c);
                cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
                cairo_rectangle(c,start,-48,end-start,494);cairo_clip(c);
                cairo_set_antialias(c,CAIRO_ANTIALIAS_DEFAULT);
                cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
                Lawn yard(c,world);
                paint(yard,(start+end-488)*.5);
            }
        }
    }

    void registerDistance(){
        constexpr int l=-12,r=period+12;
        // Brushwood and the low horizon pass behind the much narrower
        // branches. The latter meet the exposed trunk at its own register.
        stands.add({"far-brush",Material::foliage,.94},{l,-32,r,212},.90,
            [&](Sheet& sheet){
                onPaper(sheet,[](Lawn& yard,double u){
                    yard.paintBand(panorama::Set::Brushwood,0x392952,.76,u);
                });
            },true);
        // The brush has its own carrier now. Draw exactly the other
        // part of grove(), including the tree crossing the paper seam.
        auto& brush=world.outlines[panorama::Set::Brushwood];
        auto saved=std::move(brush);brush.clear();
        stands.add({"bare-forks",Material::foliage,.56,Relation::independent,{},.84},
            {l,-32,r,220},.68,[&](Sheet& sheet){
                onPaper(sheet,[](Lawn& yard,double u){yard.grove(u);yard.tips(u);});
            },true);
        brush=std::move(saved);
        stands.support("fence-bank",.55);
        stands.add({"rail-and-catches",Material::timber,0,Relation::planted,"fence-bank",1.86},
            {l,16,r,212},.69,[&](Sheet& sheet){
                onPaper(sheet,[](Lawn& yard,double u){yard.fence(u);});
            },true);
    }
    template<class F> void across(cairo_t* c,Point at,F paint)const{
        double start=at.x-period*std::floor(at.x/period);
        for(double u=start;u+488>0;u-=period){
            Layer restore(c);
            cairo_translate(c,-u,at.y);
            cairo_set_antialias(c,CAIRO_ANTIALIAS_NONE);
            cairo_rectangle(c,0,-30,period,420);cairo_clip(c);
            cairo_set_antialias(c,CAIRO_ANTIALIAS_DEFAULT);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
            paint(u);
        }
    }
    void draw(cairo_t* c,Point at,Camera movement,double vertical){
        Lawn yard(c,world);
#if defined(PLAYPHRASEME_SOLO)
        yard.sky();
        across(c,at,[&](double u){yard.sky();yard.grass(u);});
#else
        procession::RollingSet field(c,world,paper);
        Gradient sky(0,at.y-6.,0,at.y+148.);
        sky.at(0,0x21183e);sky.at(.31,0x412e60);sky.at(.61,0x604273);
        sky.at(.87,0xa5789d);sky.at(1,0x976b96);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(sky.p,CAIRO_DITHER_BEST);
#endif
        field.paint(sky);
        across(c,at,[&](double u){field.meadow(u);paper.paint(c);});
#endif
        stands.expose(c,movement,at,vertical,"far-brush");
        // The measured tips touch both the front bark and the forks
        // inked in Details. Their light is softer than the trunk but
        // the joints have to travel with it through the entire pan.
        stands.expose(c,{},at,0.,"bare-forks");
        stands.expose(c,movement,at,vertical,"rail-and-catches");
        across(c,at,[&](double u){
            // Reflect light before the nearer roots and figures. Only the
            // row of stones is behind this air, never the open foreground.
            cairo_push_group(c);
            yard.stones(u);
            stoneAir(c);
            cairo_pop_group_to_source(c);cairo_paint(c);
            earthLine(c,u);
            yard.foreground(u);
#if !defined(PLAYPHRASEME_SOLO)
            procession::Details details(c);
            details.openSky(u);details.forks(u);details.caps(u);details.anchors(u);
#endif
        });
        colour::baseMarks(c,at);
    }
public:
    explicit RollingYard(int d):stands(d,
#if defined(PLAYPHRASEME_SOLO)
        {0x9392ab,.183,.93,.16}
#else
        {0x8589a5,.171,.84,.13}
#endif
        ),scale(d){
#if !defined(PLAYPHRASEME_SOLO)
        procession::reveal(world);
#endif
        registerDistance();
    }
    void expose(cairo_t* c,const Cue& cue,Point at){
        auto movement=parallax(cue,at);
        if(!held||previous.x!=at.x||previous.y!=at.y||shift!=movement.travel){
            if(!held){
                held=std::make_unique<Sheet>(488*scale,360*scale);
                cairo_scale(held->ctx,scale,scale);
            }
            Layer save(held->ctx);
            // Only the split has a sustained measured rise. A change
            // of gate position elsewhere is insufficient evidence for it.
            double rise=shot(cue.drawing).view==View::Fold?.081*(11.5625-at.y):0.;
            draw(held->ctx,at,movement,rise);
            held->check();previous=at;shift=movement.travel;
        }
        place(c,*held);
    }
};
} // namespace playphraseme::relief

#if defined(PLAYPHRASEME_SOLO)
namespace panorama {
#else
namespace procession {
#endif
class Stage : public RegisteredStage {
    mutable std::unique_ptr<playphraseme::relief::RollingYard> scene;
public:
    void paint(cairo_t* c,const Cue& cue)const{
        if(!scene)scene=std::make_unique<playphraseme::relief::RollingYard>(
            playphraseme::relief::density(c));
        auto at=camera(cue);
#if defined(PLAYPHRASEME_SOLO)
        at.x=1350.-at.x;
#endif
        scene->expose(c,cue,at);
    }
};
}
