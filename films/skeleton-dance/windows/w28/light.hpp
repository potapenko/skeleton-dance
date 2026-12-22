#pragma once
#include "gesture.hpp"

namespace playphraseme::w28 {

constexpr Color outline=0x100d25;
struct Light : Brush {
    using Brush::Brush;

    // The bird keeps its own dawn light, independent of the musicians.
    // Only the alpha of the freshly drawn vector path enters innerLight.
    void finish(double width,const Gradient& g,Point direction,Color rim,double strength){
        color(outline);
        cairo_set_line_width(c,width);
        cairo_stroke_preserve(c);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        fill(white);
        cairo_pattern_t* coverage=cairo_pop_group(c);
        cairo_set_source(c,g.p);
        cairo_mask(c,coverage);
        innerLight(coverage,direction,rim,strength);
        cairo_pattern_destroy(coverage);
    }

    // The two bodies stay in the same clearing. Match its upper and
    // lower bone materials even as the second dancer rises overhead.
    // The skull carries its own lamp. Ground bounce depends on height,
    // never on progress into this window.
    void ivory(Sheet& sheet,Point centre,bool lower,const Gesture& action){
        // The finger on the grass under the diagonal one retains about
        // three fifths of the exposed bone light. The short return emerges
        // again at the wrist. Carry this small penumbra with the hand.
        const auto& pose=action.pose();
        const bool folded=lower&&pose.key>=7040&&pose.key<7072;
        const Point wrist=folded?action.move(pose.second[4].p,partner):Point{};
        color(0x0a0820);
        cairo_set_line_width(c,3.05);
        cairo_stroke_preserve(c);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        color(white);
        cairo_set_line_width(c,.32);
        cairo_stroke_preserve(c);
        cairo_fill(c);
        auto alpha=cairo_pop_group(c);
        cairo_surface_t* mask=nullptr;
        if(cairo_pattern_get_surface(alpha,&mask)!=CAIRO_STATUS_SUCCESS||
           cairo_image_surface_get_format(mask)!=CAIRO_FORMAT_A8||
           cairo_image_surface_get_width(mask)!=sheet.width||
           cairo_image_surface_get_height(mask)!=sheet.height){
            cairo_pattern_destroy(alpha);
            throw std::runtime_error("Expected full-frame A8 enamel coverage");
        }
        // Use the fresh vector coverage, before any lighting or colour
        // operation. Read nothing from the background except at a blended
        // subpixel edge. Neighbouring pieces receive the same field.
        cairo_surface_flush(mask);
        const auto surface=cairo_image_surface_get_data(mask);
        const int pitch=cairo_image_surface_get_stride(mask);
        auto dest=sheet.data();
        const int stride=cairo_image_surface_get_stride(sheet.surface);
        const double scale=sheet.height/360.;
        const int reach=std::max(1,int(std::ceil(scale*2.05)));
        std::vector<double> slope(reach);
        double norm=0.;
        for(int i=0;i<reach;++i){
            const double s=(i+.5)/reach;
            slope[i]=1.-s*s;
            norm+=slope[i];
        }
        for(double& v:slope)v*=15./(norm*255.);
        const Color mid=lower?0xe3d0aa:0xfae8c4;
        const Color high=lower?0xfeefd0:0xfff9dd;
        const Color low=lower?0xc5b6a6:0xddc99f;
        for(int j=0;j<sheet.height;++j){
            const auto row=surface+j*pitch;
            auto output=reinterpret_cast<uint32_t*>(dest+j*stride);
            double y=(j+.5)/scale,ground=.34*range(y,160.,320.);
            for(int i=0;i<sheet.width;++i){
                if(!row[i])continue;
                double x=(i+.5)/scale,dx=x-centre.x,dy=y-centre.y;
                double u=(dx+12.)/57.,v=(dy+14.)/73.;
                double local=unit(u*u+v*v);
                double dome=1.-range(std::hypot(dx,dy),37.,71.);
                // Two signed derivatives, integrated over the soft edge.
                // A uniform surface contributes zero, including a hold.
                double bevel=0.;
                if(std::min({i,j,sheet.width-i-1,sheet.height-j-1})>=reach){
                    const auto p=row+i;
                    for(int d=1;d<=reach;++d)
                        bevel+=slope[d-1]*((int(p[d])-p[-d])+(int(p[pitch*d])-p[-pitch*d]));
                }
                const double opacity=row[i]/255.;
                double shade=0.;
                if(folded&&y>wrist.y-15.&&x<wrist.x-20.){
                    const double across=x-wrist.x,down=y-wrist.y;
                    const double tip=range(across,-47.,-41.)*(1.-range(across,-29.,-22.));
                    shade=tip*range(down,-15.,-10.)*(1.-range(down,-1.,3.))*
                          lerp(.14,.43,range(down,-7.,-4.));
                }
                uint32_t rgb=0xff000000;
                for(int shift:{16,8,0}){
                    double shadow=(low>>shift)&255;
                    double bone=lerp((mid>>shift)&255,shadow,ground);
                    double faceLight=lerp((high>>shift)&255,shadow,local);
                    double level=std::clamp(lerp(bone,faceLight,dome)+bevel,0.,255.);
                    level=lerp(level,(outline>>shift)&255,shade);
                    rgb|=uint32_t(std::lround(lerp((output[i]>>shift)&255,level,opacity)))<<shift;
                }
                output[i]=rgb;
            }
        }
        cairo_surface_mark_dirty(sheet.surface);
        cairo_pattern_destroy(alpha);
    }

    void feathers(){
        Gradient g(109,-2,233,334);
        g.at(0,0x231b38);g.at(.42,0x141129);
        g.at(.68,0x100d23);g.at(1,0x191432);
        finish(.53,g,{.45,1.07},0xde7480,.31);
    }

    void bladeOfComb(Point centre){
        Gradient g(centre.x-19,centre.y-35,centre.x+5,centre.y+43);
        g.at(0,0xff5740);g.at(.32,0xef3835);g.at(.65,0xd22742);g.at(1,0x991d46);
        finish(2.93,g,{.47,1.31},0xffac68,.77);
    }

    void flesh(Material kind,Point centre){
        if(kind==feet){
            Gradient leg(169,201,223,362);
            leg.at(0,0xffe2a3);leg.at(.76,0xffc57c);leg.at(1,0xf2a461);
            finish(2.42,leg,{-.9,-1.25},0x9d443d,.68);
        }else if(kind==shaft){
            Gradient skin(273,158,382,71);
            skin.at(0,0xffce8c);skin.at(.58,0xffdfa0);skin.at(1,0xf3ad7a);
            finish(2.3,skin,{.41,1.0},0xfff9da,.81);
        }else{
            Gradient g(centre.x,centre.y-11,centre.x+5,centre.y+29);
            g.at(0,0xfff8df);g.at(.32,0xffefbf);g.at(.61,0xffd77e);g.at(1,0xf59c5a);
            finish(2.91,g,{.4,1.1},0xfff9ea,.75);
        }
    }
    void floor(const Gesture& action,int n,bool playerVisible,bool partnerVisible){
        const Pose& pose=action.pose();
        if(playerVisible){
            for(int id:{0,2}){
                Point foot=action.move(pose.lead[id].p,player);
                halo({foot.x+(id?18:-18),foot.y+6},59,6.4,0x07081a,.59);
            }
        }
        if(!partnerVisible)return;
        if(n<7073){
            if(n<7040){
                halo({260,318},73,8,0x09091c,.46);
                halo({393,322},94,9,0x09091c,.48);
            }else{
                halo({334,338},156,20,0x0c0922,.43);
            }
        }else if(n>=7093){
            halo({360,344},64,9,0x09091b,.66);
            if(n>=7095)halo({306,341},135,11,0x09091b,.53);
        }
    }
};
} // namespace playphraseme::w28
