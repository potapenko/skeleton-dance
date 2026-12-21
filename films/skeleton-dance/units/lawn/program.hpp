#pragma once
#include "paint.hpp"

namespace panorama {
// The caller supplies a context already scaled to the 488 x 360 film grid.
class Stage {
    Set set;
public:
    Point camera(const Cue& cue)const{return set.camera(cue);}
    void paint(cairo_t* ctx,const Cue& cue)const{
        Layer save(ctx);
        Lawn(ctx,set).draw(set.camera(cue));
    }
    // A stride study also carries a copy of the measured background.
    // Both actors must see exactly the registration used to build the pan.
    template<class T> void checkEmbedded(T& input)const{
        for(const auto& group:set.outlines){
            auto copy=input.curves();
            if(group.size()!=copy.size())throw std::runtime_error("Different layer count");
            for(size_t i=0;i<group.size();++i){
                if(group[i].size()!=copy[i].size())throw std::runtime_error("Changed scenery path");
                for(size_t j=0;j<group[i].size();++j){
                    Point p=group[i][j],q=copy[i][j];
                    if(p.x!=q.x||p.y!=q.y)throw std::runtime_error("Different scenery coordinates");
                }
            }
        }
    }
};
class Background {
    Stage stage;
    Sheet frame;
public:
    explicit Background(int height):frame(height*61/45,height){
        cairo_scale(frame.ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& cue){
        stage.paint(frame.ctx,cue);
        frame.check();return frame;
    }
};
} // namespace panorama

#ifndef PLAYPHRASEME_EMBED
namespace assignment {using Player=panorama::Background;}
#endif
