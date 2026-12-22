#pragma once
#include "../../cemetery.hpp"

namespace dare {

// Matte ink with a weak, broad lunar reflection. Neither height of the
// spine nor distance to an edge changes the coat colour. Both actors and
// every exposed hair see the same incident field at a given camera point.
class Ink {
    playphraseme::Sheet swatch;
    bool flat;
    static double threshold(unsigned x,unsigned y){
        // A stationary four-by-four stratification. Each sixteen-sample
        // group covers the rounding interval, independent of time.
        static constexpr unsigned rank[4][4]={
            {0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}
        };
        return (rank[y&3][x&3]+.5)/16.;
    }
public:
    Ink(int height,const cats::Style& look)
        :swatch(look.flat?1:height*61/45,look.flat?1:(height*254+359)/360),flat(look.flat){
        if(flat)return;
        const double pixel=360./height;
        const auto stride=cairo_image_surface_get_stride(swatch.surface);
        auto data=swatch.data();
        for(int j=0;j<swatch.height;++j){
            auto row=reinterpret_cast<std::uint32_t*>(data+stride*j);
            double y=((j+.5)*pixel-look.lightY)/185.;
            for(int i=0;i<swatch.width;++i){
                double x=((i+.5)*pixel-look.lightX)/292.;
                double moon=1./(1.+x*x+y*y);
                // Accumulate on the surface before the only quantization.
                double d=threshold(i,j);
                auto quantize=[d](double v){return std::uint32_t(v+d);};
                row[i]=0xff000000u|(quantize(15.+7.*moon)<<16)
                       |(quantize(15.+5.*moon)<<8)|quantize(28.+3.*moon);
            }
        }
        cairo_surface_mark_dirty(swatch.surface);
    }
    void cover(cairo_t* c,cairo_pattern_t* mask) const {
        playphraseme::Layer layer(c);
        if(flat)cairo_set_source_rgb(c,16./255.,16./255.,16./255.);
        else{
            // Match device samples exactly, without filtering the pattern.
            cairo_matrix_t matrix;
            cairo_get_matrix(c,&matrix);
            cairo_set_source_surface(c,swatch.surface,0,0);
            auto source=cairo_get_source(c);
            cairo_pattern_set_matrix(source,&matrix);
            cairo_pattern_set_filter(source,CAIRO_FILTER_NEAREST);
        }
        cairo_mask(c,mask);
    }
};
} // namespace dare
