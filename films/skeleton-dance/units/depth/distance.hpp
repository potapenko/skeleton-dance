#pragma once
#include "light.hpp"

namespace playphraseme::depth {


// The air between the camera and a particular row scatters a little of
// its light. Work on that row's premultiplied paint alone, before any
// closer object is drawn. There is no memory of the preceding frame.
struct Distance {
    struct Sample {
        float b,g,r,a;
        Sample operator+(Sample v)const{return {b+v.b,g+v.g,r+v.r,a+v.a};}
        Sample operator-(Sample v)const{return {b-v.b,g-v.g,r-v.r,a-v.a};}
        Sample operator*(float s)const{return {b*s,g*s,r*s,a*s};}
    };
    using Field=std::vector<Sample>;

    // A separable tent with fractional support retains thin features at
    // the preview scale. Repeated sums keep the cost linear in coverage.
    static void spread(Field& field,Field& temp,int w,int h,double radius){
        int n=int(radius);
        float f=float(radius-n),weight=1.f/(2*n+1+2*f);
        auto pass=[&](int width,int height,int sx,int sy,Field& out,const Field& in){
            for(int j=0;j<height;++j){
                auto read=[&](int i){return in[j*sy+std::clamp(i,0,width-1)*sx];};
                Sample sum{};
                for(int i=-n;i<=n;++i)sum=sum+read(i);
                for(int i=0;i<width;++i){
                    out[j*sy+i*sx]=(sum+(read(i-n-1)+read(i+n+1))*f)*weight;
                    sum=sum-read(i-n)+read(i+n+1);
                }
            }
        };
        pass(w,h,1,w,temp,field);
        pass(h,w,w,1,field,temp);
    }

    template<class F> static void layer(cairo_t* c,bool flat,Point lo,Point hi,
                                         double softness,double scatter,F draw){
        if(flat){draw();return;}
        Layer restore(c);
        cairo_rectangle(c,lo.x,lo.y,hi.x-lo.x,hi.y-lo.y);cairo_clip(c);
        cairo_push_group_with_content(c,CAIRO_CONTENT_COLOR_ALPHA);
        draw();
        auto group=cairo_pop_group(c);
        cairo_surface_t* plane=nullptr;
        if(cairo_pattern_get_surface(group,&plane)!=CAIRO_STATUS_SUCCESS ||
           cairo_image_surface_get_format(plane)!=CAIRO_FORMAT_ARGB32){
            cairo_pattern_destroy(group);
            throw std::runtime_error("Missing distance layer");
        }
        cairo_surface_flush(plane);
        int w=cairo_image_surface_get_width(plane),h=cairo_image_surface_get_height(plane);
        int stride=cairo_image_surface_get_stride(plane);
        auto pixels=cairo_image_surface_get_data(plane);
        double dx=softness,dy=0;cairo_user_to_device_distance(c,&dx,&dy);
        double width=std::hypot(dx,dy);
        Field paint(w*h),temp(w*h);
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){
            auto p=pixels+j*stride+4*i;
            paint[j*w+i]={float(p[0]),float(p[1]),float(p[2]),float(p[3])};
        }
        spread(paint,temp,w,h,width*.79);
        spread(paint,temp,w,h,width);
        auto fine=paint;
        spread(paint,temp,w,h,width*2.39);
        spread(paint,temp,w,h,width*2.04);
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){
            auto p=pixels+j*stride+4*i;
            Sample mix=fine[j*w+i]*float(1.-scatter)+paint[j*w+i]*float(scatter);
            auto q=[](float ch,int top){return std::uint8_t(std::clamp(int(ch+.5f),0,top));};
            p[3]=q(mix.a,255);p[0]=q(mix.b,p[3]);p[1]=q(mix.g,p[3]);p[2]=q(mix.r,p[3]);
        }
        cairo_surface_mark_dirty(plane);
        cairo_set_source(c,group);cairo_paint(c);cairo_pattern_destroy(group);
    }
};
} // namespace playphraseme::depth
