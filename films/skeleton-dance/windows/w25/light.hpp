#pragma once
#include "poses.hpp"

namespace fiddle {
// Each material has a single continuous field across all of its paths.
// Trace the light from the lower edge once, inside fresh Cairo coverage.
// No recorded light, plate or texture participates.
struct Moonlight {
    Brush& b;
    cairo_t* c;
    static constexpr Color inkLine=0x0a0820;
    Gradient ivory,skull,coat,mask,tongue,bow;
    Moonlight(Brush& brush,Point brow):
       b(brush),c(b.c),ivory(139,-37,235,340),
       skull(brow.x-12,brow.y-17,88),coat(167,66,341,346),
       mask(256,273,274,326),tongue(265,283,284,334),bow(10,12,388,220){
        ivory.at(0,0xfff4d6);ivory.at(.42,0xffedca);ivory.at(.73,0xf1dabc);
        ivory.at(1,0xdec9ac);
        skull.at(0,0xfffbe4);skull.at(.34,0xfff0ce);skull.at(.7,0xe4cca7);
        skull.at(1,0xb7b0ae);
        coat.at(0,0x2f2445);coat.at(.55,0x191632);coat.at(1,0x0c0921);
        mask.at(0,0xffefce);mask.at(.66,0xf7e5c5);mask.at(1,0xe1c5ac);
        tongue.at(0,0xffedcb);tongue.at(.42,0xffc8ae);tongue.at(1,0xf09a93);
        bow.at(0,0xfff9df);bow.at(.52,0xffedc9);bow.at(1,0xffeac4);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        for(auto* p:{&ivory,&skull,&coat,&mask,&tongue,&bow})
            cairo_pattern_set_dither(p->p,CAIRO_DITHER_BEST);
#endif
    }
    void shade(const Gradient& g,Point ray,Color col,double amount){
        cairo_set_source(c,g.p);
        cairo_fill_preserve(c);
        double l,t,r,d;
        cairo_fill_extents(c,&l,&t,&r,&d);
        if(r<=0||d<=0||l>=488||t>=360)return;
        auto path=cairo_copy_path(c);
        Layer state(c);
        cairo_new_path(c);
        cairo_rectangle(c,l-1,t-1,r-l+2,d-t+2);
        cairo_clip(c);
        cairo_append_path(c,path);
        cairo_path_destroy(path);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        b.color(0xffffff);
        cairo_fill_preserve(c);
        auto edge=cairo_pop_group(c);
        b.innerLight(edge,ray,col,amount);
        cairo_pattern_destroy(edge);
    }
    // Every neighbouring piece of the coat contributes coverage once.
    // A projected haunch does not cast another rim across its own belly.
    void fur(const std::vector<Part>& parts,size_t first,size_t stop){
        double left=488,top=360,r=0,d=0;
        for(auto i=first;i<stop;++i){
            auto& p=parts[i];
            double border=2.+*std::max_element(p.width.begin(),p.width.end())*
                            std::max({1.,p.start,p.finish});
            for(auto v:p.v){
                left=std::min(left,v.x-border);r=std::max(r,v.x+border);
                top=std::min(top,v.y-border);d=std::max(d,v.y+border);
            }
        }
        if(left>=r||top>=d)return;
        Layer state(c);
        cairo_rectangle(c,left,top,r-left,d-top);
        cairo_clip(c);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        for(auto i=first;i<stop;++i){
            b.color(0xffffff);
            contour(b,parts[i]);
            cairo_fill_preserve(c);
            b.stroke(std::max(.1,parts[i].pen),0xffffff,.58);
        }
        auto coverage=cairo_pop_group(c);
        cairo_set_source(c,coat.p);
        cairo_mask(c,coverage);
        // The tail passes over the chest while the rump stays behind
        // the shin. Illuminate both from their joint outer edge even
        // where the player separates the two painting operations.
        const int depth=parts[first].z;
        if(depth==haunch||depth==string){
            cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
            b.color(0xffffff);
            cairo_mask(c,coverage);
            for(auto& other:parts){
                if(other.dye!=Dye::coat||other.z==depth)continue;
                if(other.z!=haunch&&other.z!=string)continue;
                contour(b,other);
                cairo_fill(c);
            }
            auto joint=cairo_pop_group(c);
            cairo_push_group(c);
            b.innerLight(joint,{1.43,2.06},0x8885b0,.46);
            cairo_pattern_destroy(joint);
            cairo_pop_group_to_source(c);
            cairo_mask(c,coverage);
        }else b.innerLight(coverage,{1.43,2.06},0x8885b0,.46);
        cairo_pattern_destroy(coverage);
    }
    void paint(const std::vector<Part>& parts){
        for(size_t j=0;j<parts.size();){
            if(parts[j].dye!=Dye::coat){draw(parts[j++]);continue;}
            auto end=j+1;
            while(end<parts.size()&&parts[end].dye==Dye::coat)++end;
            fur(parts,j,end);
            j=end;
        }
    }
    void draw(const Part& p){
        contour(b,p);
        if(!p.closed){b.stroke(p.pen,inkLine);return;}
        switch(p.dye){
        case Dye::bone:shade(ivory,{-1.39,-2.2},0x777794,.77);break;
        case Dye::face:shade(skull,{-3.42,-5.8},0x827489,.63);break;
        case Dye::bow:shade(bow,{-.46,-1.3},0x90797f,.62);break;
        case Dye::point:cairo_set_source(c,bow.p);cairo_fill_preserve(c);break;
        case Dye::tongue:shade(tongue,{-1.1,-2.6},0xb34555,.68);break;
        case Dye::pad:shade(mask,{-1.12,-2.1},0xb0827f,.65);break;
        case Dye::coat:throw std::logic_error("Shade the coat together");
        case Dye::socket:b.color(0x100c23);cairo_fill_preserve(c);break;
        case Dye::ink:b.color(inkLine);cairo_fill_preserve(c);break;
        }
        if(p.pen>0)b.stroke(p.pen,inkLine);
        else cairo_new_path(c);
    }
};
} // namespace fiddle
