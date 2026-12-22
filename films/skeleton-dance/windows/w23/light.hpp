#pragma once
#include "motion.hpp"

namespace mallets {
// The white of a bone is shared by all its pieces. In a drawing group
// red stores its coverage, green selects the player. The remaining
// opacity is ink. All three are produced by the paths for this pose.
class Light {
    int scale;
    struct Reach {float a,b;};
    std::vector<Reach> top,bottom;
    static float clamp(float x) {return std::clamp(x,0.f,1.f);}
    static float roundOff(int x,int y) {
        uint32_t v=uint32_t(x)*0x4f1bbcdcU+uint32_t(y)*0x94193629U;
        v=(v^(v>>16))*0x7feb352dU;
        return float(v>>20)/4096.f;
    }
    // Attenuate from a real edge with a continuous falloff. A socket
    // or an intercostal space interrupts the surface on either pass.
    void edge(Sheet& layer,bool towardsFloor) {
        int w=layer.width,h=layer.height;
        auto pixels=reinterpret_cast<uint32_t*>(layer.data());
        int stride=cairo_image_surface_get_stride(layer.surface)/4;
        std::fill(top.begin(),top.end(),Reach{1.f,1.f});
        const float a=std::exp(-1.f/(scale*1.18f));
        const float b=std::exp(-1.f/(scale*4.55f));
        for(int j=0;j<h;++j) {
            auto row=pixels+stride*(towardsFloor?j:h-1-j);
            top[0]=top[1];
            top[w+1]=top[w];
            for (int i=1;i<=w;++i) {
                auto& pixel=row[i-1];
                unsigned white=(pixel>>16)&255;
                if (!white) {bottom[i]={1.f,1.f};continue;}
                auto u=top[i],v=top[towardsFloor?i+1:i-1];
                float cover=white/255.f;
                float shortRay=.58f*u.a+.42f*v.a,longRay=.58f*u.b+.42f*v.b;
                bottom[i]={1.f-cover*(1.f-shortRay*a),1.f-cover*(1.f-longRay*b)};
                float light=.64f*shortRay+.36f*longRay;
                if (towardsFloor) pixel|=unsigned(255.f*light+.5f);
                else {
                    float incident=float(pixel&255)/255.f;
                    float response=.5f+.33f*incident-.47f*light;
                    pixel=(pixel&0xffffff00U)|unsigned(255.f*clamp(response)+.5f);
                }
            }
            top.swap(bottom);
        }
    }
public:
    explicit Light(int height):scale(height/360),top(height*61/45+2),bottom(top){}
    void finish(Sheet& layer,Point crown,Point answer,Point wrist,Point end) {
        edge(layer,true);
        edge(layer,false);
        auto pixels=reinterpret_cast<uint32_t*>(layer.data());
        int pitch=cairo_image_surface_get_stride(layer.surface)/4;
        const float unit=1.f/scale;
        crown=crown+Point{-11,-11};
        answer=answer+Point{-12,-10};
        // The working hand comes right down into the rib fan.
        // Only the surfaces behind that hand lose key light. The
        // contacts on the ground and the clearing stay untouched.
        Point cover=mix(wrist,end,.53)+Point{4,5};
        float weight=ramp((wrist.y-205.)/20.)*ramp((end.y-222.)/28.);
        for(int j=0;j<layer.height;++j) {
            auto row=pixels+j*pitch;
            float y=(j+.5f)*unit;
            for(int i=0;i<layer.width;++i) {
                auto& v=row[i];
                if(!v)continue;
                unsigned alpha=v>>24,ivory=(v>>16)&255;
                if(!ivory && alpha==255){v=0xff0a0820;continue;}
                float x=(i+.5f)*unit;
                float front=ivory?float((v>>8)&255)/ivory:0;
                float wrap=(v&255)/255.f-.5f;
                Point at=front>.5f?crown:answer;
                float dx=x-float(at.x),dy=y-float(at.y);
                float radius2=dx*dx+dy*dy;
                float glow=std::max(0.f,1.f-radius2/(front>.5f?2100.f:2850.f));
                float beam=glow*glow;
                float sx=x-float(cover.x),sy=y-float(cover.y);
                float penumbra=ramp((4900.f-sx*sx-sy*sy)/4400.f);
                float ribs=ramp((x-282.f)/45.f)*ramp((432.f-x)/37.f)*ramp((305.f-y)/21.f);
                float behind=37.f*weight*ribs*penumbra;
                // The bright side of each forehead turns into the
                // cooler jaw. Roll the highest values off continuously.
                float up=clamp((y-139.f)/160.f);
                float low=clamp((y-235.f)/82.f);
                float out=clamp((x-331.f)/98.f)*clamp((312.f-y)/49.f);
                float chin=ramp((dy-20.f)/27.f)*ramp((46.f-std::abs(dx-9.f))/23.f)
                           *ramp((84.f-dy)/25.f);
                float lower=230.f-10.5f*low-11.5f*out+40.5f*beam-behind;
                float upper=236.f-10.5f*up+22.f*beam-8.f*chin;
                float spare=255.f-(lower+(upper-lower)*front+47.f*wrap);
                float base=255.f-.5f*(spare+std::sqrt(spare*spare+16.f));
                float green=base-15.f+(1.f+7.f*front)*beam;
                float blue=base-50.f+(6.f-2.f*front)*low*low+8.f*front*beam;
                float grain=roundOff(i,j);
                auto paint=[&](float value,float pen){
                    return unsigned(std::min(float(alpha),(ivory*value+(alpha-ivory)*pen)/255.f+grain));
                };
                unsigned r=paint(base,10);
                unsigned g=paint(green,8);
                unsigned b=paint(blue,32);
                v=(alpha<<24)|(r<<16)|(g<<8)|b;
            }
        }
        cairo_surface_mark_dirty(layer.surface);
    }
};
} // namespace mallets
