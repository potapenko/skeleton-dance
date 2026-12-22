#pragma once
#include "camera.hpp"

namespace playphraseme::relief {
// Only an actor-free layer can be supplied here. Paint the same exposed
// surface with its distance response fading out before the next plane.
// This protects the near side slabs that share a brush with a far rail.
inline void recede(Sheet& layer,double width,double begin,double end,Color colour,double strength){
    const int h=layer.height,w=layer.width;
    Sheet softened(w,h);
    softened.copy(layer);
    {
        Layer keep(softened.ctx);
        cairo_set_operator(softened.ctx,CAIRO_OPERATOR_ATOP);
        Brush(softened.ctx).paint(colour,strength);
    }
    scatter(softened,width*h/360.,.115);
    auto here=layer.data(),far=softened.data();
    for(int y=0;y<h;++y){
        double weight=range((y+.5)*360./h,end,begin);
        if(weight==0)break;
        int k=std::lround(weight*256.);
        auto p=here+4*w*y,q=far+4*w*y;
        for(int i=0;i<w*4;++i)p[i]=(p[i]*(256-k)+q[i]*k+128)>>8;
    }
    cairo_surface_mark_dirty(layer.surface);
}

#if PLAYPHRASEME_WINDOW == 13
class HidingPlace {
    call_and_hide::Survey survey;
    Sheet back,frame;
    std::unique_ptr<Stack> garden;
    int last=-1;
    void build(bool bird){
        using call_and_hide::Light;
        Layer restore(back.ctx);
        if(bird){
            garden.reset();
            Light::field(back,Light::moon,1.05);
            scatter(back,.37*back.height/360.,.125);
            call_and_hide::Set(back.ctx).perch(survey);
            return;
        }
        Light::field(back,Light::dusk,1.24);
        garden=std::make_unique<Stack>(back.height/360,Air{0x928ba0,.188,.89,.18});
        garden->add({"wood-and-broken-rail",Material::foliage,.89,
                     Relation::independent,{},1.72},field,.87,[&](Sheet& p){
            call_and_hide::Set(p.ctx).horizon(survey);
        });
        garden->add({"turf",Material::soil,.31},field,0,[&](Sheet& p){
            call_and_hide::Set(p.ctx).earth(survey);
        });
        garden->add({"flanking-stones",Material::stone,0,Relation::planted,"turf"},
            field,.45,[&](Sheet& p){call_and_hide::Set(p.ctx).masonry();});
        // The upper edge hides the body, then holds the emerging hand.
        // Keep the original ink and top reflection at the grip.
        garden->add({"hiding-stone",Material::stone,0,Relation::planted,"turf",.24},
            field,0,[&](Sheet& p){
                call_and_hide::Set(p.ctx).marker();
                depth::Turf(p.ctx,false).fringe({{209,164},{261,161},.94,3869},
                                                5.3,0x262644,0x68748f,.82);
            });
        // The drawing uses one seeded stroke sequence for six clumps.
        // The first five end above 200. The last starts below 220 at
        // the tree. Evaluate the same sequence on each attached layer.
        garden->add({"marker-grass",Material::soil,0,Relation::carried,"turf"},
            {0,90,488,210},0,[&](Sheet& p){call_and_hide::Set(p.ctx).roots();});
        garden->add({"right-tree",Material::timber,.085},field,0,[&](Sheet& p){
            call_and_hide::Set(p.ctx).trunk();
        });
        garden->add({"tree-roots",Material::soil,0,Relation::carried,"right-tree"},
            {352,210,490,270},0,[&](Sheet& p){call_and_hide::Set(p.ctx).roots();});
    }
public:
    explicit HidingPlace(int h):back(h*61/45,h),frame(h*61/45,h){
        for(auto c:{frame.ctx,back.ctx})cairo_scale(c,h/360.,h/360.);
    }
    Sheet& draw(const Cue& cue){
        bool bird=cue.drawing<3069||cue.drawing>=3197;
        if(int(bird)!=last){build(bird);last=int(bird);}
        frame.copy(back);
        Layer restore(frame.ctx);
        if(bird){
            if(!emptySet)call_and_hide::Call(frame.ctx,survey,cue,false).draw();
        }
        else {
            garden->expose(frame.ctx,parallax(cue));
            if(!emptySet)call_and_hide::Dancer(frame.ctx,false).draw(survey,cue);
        }
        frame.check();return frame;
    }
};
#elif PLAYPHRASEME_WINDOW == 14
class Projectile {
    photographed::Survey paths;
    photographed::Layers cast;
    Sheet back,frame;
    int last=-1;
public:
    explicit Projectile(int h):back(h*61/45,h),frame(h*61/45,h){
        for(auto c:{back.ctx,frame.ctx})cairo_scale(c,h/360.,h/360.);
    }
    Sheet& draw(const Cue& cue,colour::Grade& grade){
        bool burst=cue.drawing>=3333;
        if(last!=int(burst)){
            photographed::Stage set(back.ctx,paths,false);
            set.field(back,burst);
            if(burst){
                scatter(back,.37*back.height/360.,.125);
                set.perch();
            }else{
                Sheet inclines(back.width,back.height);
                cairo_scale(inclines.ctx,back.height/360.,back.height/360.);
                photographed::Stage(inclines.ctx,paths,false).cemetery();
                recede(inclines,.58,138,184,0x90889e,.113);
                place(back.ctx,inclines);
                depth::Turf grass(back.ctx,false);
                grass.fringe({{66,222.8},{93,225.8},.84,1607},4.25,0x363656,0x8991a2,.78);
            }
            last=int(burst);
        }
        frame.copy(back);
        if(emptySet)return grade.expose(frame,cue,{});
        photographed::Cast players(frame.ctx,paths,cast);
        if(burst)players.onBranch(cue);else players.thrower(cue);
        auto& result=grade.expose(frame,cue,{});
        // Keep the ivory mask from the colour printer on both passes
        // across the disc, including the face on its way out of view.
        int n=cue.drawing;
        if((n>=3335&&n<=3342)||(n>=3361&&n<=3366)){
            Sheet skull(frame.width,frame.height);
            cairo_scale(skull.ctx,frame.height/360.,frame.height/360.);
            photographed::Layers only;
            only.feathers=only.owl=false;only.flat=true;
            photographed::Cast(skull.ctx,paths,only).onBranch(cue);
            Layer keep(result.ctx);
            cairo_identity_matrix(result.ctx);
            cairo_set_source_surface(result.ctx,frame.surface,0,0);
            cairo_mask_surface(result.ctx,skull.surface,0,0);
        }
        result.check();return result;
    }
};
#elif PLAYPHRASEME_WINDOW == 15
class Heads {
    photographed::Player actors;
    std::unique_ptr<Stack> scenery;
    void prepare(bool close){
        using four_faces::Cemetery;
        const auto& ground=close?actors.input.marker:actors.input.clearing;
        int scale=actors.plate.height/360;
        scenery=std::make_unique<Stack>(scale,Air{0x888ba0,close?.16:.218,.9,.16});
        scenery->add({"open-field",Material::sky,1.},field,0,[&](Sheet& p){
            Cemetery ink(p.ctx,false);ink.sky(p,close);ink.verge(close);
        });
        scenery->add({"broken-hedge",Material::foliage,.92},field,.85,[&](Sheet& p){
            Cemetery ink(p.ctx,false);ink.hedge(ground);
            if(close)ink.weeds(true);else ink.highTwigs();
        });
        scenery->add({"back-slabs",Material::stone,.54,Relation::independent,{},.34},
            field,0,[&](Sheet& p){
                Cemetery ink(p.ctx,false);
                if(close)ink.farFence();
                else {
                    // A cut-off slab in the lower right is part of
                    // the front apron. The clear space at y=288
                    // separates it completely from the rear stones.
                    Layer rear(p.ctx);
                    cairo_rectangle(p.ctx,0,0,488,288);ink.clip();
                    ink.distance();
                }
                // The two side monuments and the cropped lower cap belong
                // nearer the camera than the narrow strokes at the skyline.
                if(close)recede(p,.56,155,183,0x92849c,.102);
                else recede(p,.65,116,164,0x918da4,.126);
                if(!close){
                    depth::Turf grass(p.ctx,false);
                    grass.fringe({{253,164},{293,159},.9,991},4.,0x434160,0xa6a0ab,.72);
                    grass.fringe({{40,158},{62,154},.66,229},3.,0x393852,0x9e96b3,.75);
                    // The wide dark tuft and these two short tips in
                    // Cemetery::weeds(false) meet the right plinth.
                    // Keep the contact in the projection of its stone.
                    ink.halo({422,181},52,28,ink.dark(),.39);
                    ink.loop({{400,187},{405,174},{409,182},{412,176},{411,185},{419,180},
                              {420,189},{426,187},{425,192},{437,180},{433,196},{426,193},
                              {414,195},{413,191},{407,197}},.08);
                    ink.fill(ink.dark(),.33);
                    ink.blade({428,193},{430,184},{438,180},2.6,ink.dark(),.55);
                    ink.blade({442,199},{448,185},{448,178},2.2,ink.dark(),.49);
                    // The last cropped flank disappears into the same
                    // low bank. Its underside has no exposed bevel.
                    depth::Foot heel{{455,194},{490,195},1.37,3751};
                    grass.contact(heel,0x232343,.75);
                    grass.haze({477,194},27,6,0x4f586b,.56);
                    grass.fringe(heel,6.,0x303452,0x83949d,.78);
                }
            });
        scenery->add({"floor",Material::soil,.26},field,0,[&](Sheet& p){
            Cemetery ink(p.ctx,false);
            Layer terrain(p.ctx);
            if(close){
                ink.move(0,150);ink.line(117,181);ink.line(167,211);ink.line(186,223);
                ink.line(304,226);ink.line(398,196);ink.line(488,139);ink.line(488,360);
                ink.line(0,360);ink.close();ink.clip();
            }
            ink.lawn(ground);
            if(!close){
                // The longest blade starts farther down the open
                // field. Its tip crosses in front of the rooted tuft.
                ink.blade({410,205},{413,200},{419,186},3,ink.dark(),.35);
                Layer near(p.ctx);
                cairo_rectangle(p.ctx,0,288,488,72);ink.clip();
                ink.distance();
            }
        });
        scenery->add({"occluding-bevel",Material::stone,0,Relation::planted,"floor",.17},
            field,0,[&](Sheet& p){
                Cemetery ink(p.ctx,false);
                ink.slab(ground,close);
                if(close){
                    ink.halo({232,358},104,35,ink.dark(),.62);
                    ink.halo({269,344},42,22,ink.dark(),.43);
                }else{
                    ink.halo({81,291},72,29,ink.dark(),.63);
                    ink.halo({110,275},39,27,ink.dark(),.54);
                    ink.groundCover();
                }
                ink.wash(ground[16],ink.dark(),.57);ink.wash(ground[17],ink.dark(),.61);
                ink.wash(ground[13],ink.dark(),.36);ink.wash(ground[14],ink.dark(),.51);
                ink.wash(ground[15],0x878eae,.24);
                if(close)cairo_rectangle(p.ctx,215,343,67,17);
                else cairo_rectangle(p.ctx,87,292,80,32);
                ink.clip();ink.wash(ground[15],0xf6d8b6,.71);
            });
    }
public:
    explicit Heads(int h):actors(h){}
    Sheet& draw(const Cue& cue){
        const bool close=cue.drawing>=3525;
        if(actors.set!=int(close)){
            prepare(close);
            actors.set=int(close);
        }
        scenery->expose(actors.plate.ctx,parallax(cue));
        // Use the actual player's masks at the bevel, which change when
        // the two upper faces have cleared the corner.
        return emptySet?actors.plate:actors.draw(cue);
    }
};
#endif
} // namespace playphraseme::relief
