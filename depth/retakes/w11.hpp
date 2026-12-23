#pragma once
#include "frame-edge.hpp"
#include "../../films/skeleton-dance/windows/w11/choreography.hpp"
namespace assignment {
class ProjectedArc : public Articulation {
    bool original, departing;
public:
    explicit ProjectedArc(const Action& cue):Articulation(cue),original(cue.atKey),
        departing(cue.key==cue.exposure){}
    Loop animate(const Loop& path)const{
        Loop shape=Articulation::animate(path);
        if(!original){
            playphraseme::relief::CameraEdge frame;
            frame.survey(path);
            const auto count=path.size();
            for(size_t i=0;i<count;++i){
                Point free=shape[i];
                shape[i]=frame.keep(path[i],free);
                if(!departing || shape[i].y==free.y)continue;
                auto startsCut=[&](Point q){
                    return std::abs(q.y)<=.55 && q.x-path[i].x>=12.;
                };
                if(!startsCut(path[(i+1)%count]) && !startsCut(path[(i+count-1)%count]))continue;
                // Continue the tangent along the same outside curve.
                // The sockets can be equally high on a different path.
                for(auto step:{size_t(1),count-1}){
                    double travel=0.;
                    for(size_t j=1;j<count;++j){
                        auto here=(i+j*step)%count,prev=(i+(j-1)*step)%count;
                        travel+=length(path[here]-path[prev]);
                        if(travel>=10.)break;
                        double lift=std::max(0.,shape[here].y-path[here].y);
                        shape[here].y-=lift*(1.-range(travel,0.,10.));
                    }
                }
            }
        }
        return shape;
    }
};
} // namespace assignment
#define Articulation ProjectedArc
#include "../../films/skeleton-dance/windows/w11/program.hpp"
#undef Articulation
#ifndef PLAYPHRASEME_EMPTY
namespace playphraseme::colour {
// Separate the blue of the open spaces from the warm inner edge of
// an ivory rib. Keep the exposure of the approved grade, restoring
// only pigment taken from the performer by the surrounding wash.
class SoloLight : public Grade {
    ::photographed::Player material;
public:
    explicit SoloLight(int h):Grade(h),material(h,::photographed::View::monochrome){}
    Sheet& expose(Sheet& drawing,const Cue& cue,Point pan){
        auto& painted=Grade::expose(drawing,cue,pan);
        auto& actor=material.draw(cue);
        auto* dst=painted.data();
        auto* src=drawing.data();
        auto* mask=actor.data();
        for(int i=0;i<painted.width*painted.height;++i,dst+=4,src+=4,mask+=4){
            if(mask[0]<=150 || src[2]<=src[0])continue;
            const int warmth=src[2]-src[0];
            if(warmth<=dst[2]-dst[0])continue;
            const float weight=soft(150.f,210.f,mask[0])*soft(1.f,18.f,warmth);
            const float level=.2126f*(dst[2]-src[2])+.7152f*(dst[1]-src[1])+
                              .0722f*(dst[0]-src[0]);
            for(int j=0;j<3;++j){
                float p=dst[j]+(src[j]+level-dst[j])*weight;
                dst[j]=static_cast<unsigned char>(std::clamp(p+.5f,0.f,255.f));
            }
        }
        cairo_surface_mark_dirty(painted.surface);
        return painted;
    }
};
}
#define Grade SoloLight
#endif
