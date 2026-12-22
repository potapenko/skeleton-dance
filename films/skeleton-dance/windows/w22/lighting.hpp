#pragma once
#include "score.hpp"

namespace first_strikes {

// Coverage is generated afresh by Cairo from the closed enamel curves.
// A short, directional falloff models the roll on narrow bones. The head,
// jaw and teeth share a wider field. No external matte or texture is read.
class Light {
    double density;
    std::vector<float> previous, current;
    static unsigned sample(double v) {
        return static_cast<unsigned>(std::clamp(v+.5,0.,255.));
    }

    static double rounding(int x, int y) {
        uint32_t a = uint32_t(x)*0x7233b0f7u+uint32_t(y)*0x9e3779b9u;
        a ^= a >> 16;
        a *= 0x7feb352du;
        a ^= a >> 15;
        return (double(a&65535)/65535.-.5)*1.25;
    }
public:
    explicit Light(int height):density(height/360.),previous(height*61/45+2),current(previous) {}

    void shade(playphraseme::Sheet& print, Point center, bool upper, int drawing, cairo_surface_t* surface,
               double left, double top, double right, double bottom) {
        cairo_surface_flush(surface);
        if(cairo_surface_status(surface) ||
           cairo_image_surface_get_format(surface)!=CAIRO_FORMAT_A8 ||
           cairo_image_surface_get_width(surface)!=print.width ||
           cairo_image_surface_get_height(surface)!=print.height)
            throw std::runtime_error("w22 needs a full camera drawing surface");
        const unsigned char* alpha=cairo_image_surface_get_data(surface);
        const int stride=cairo_image_surface_get_stride(surface);
        const int from=std::max(0,int(left*density)-2);
        const int end=std::min(print.width,int(std::ceil(right*density))+2);
        const int y0=std::max(0,int(top*density)-2);
        const int y1=std::min(print.height,int(std::ceil(bottom*density))+2);
        const float falloff=std::exp(-1./(density*1.74));
        const double pixel=1./density;
        auto* colors=print.data();
        const int pitch=cairo_image_surface_get_stride(print.surface);
        std::fill(previous.begin(),previous.end(),1.f);
        for(int j=y0;j<y1;++j) {
            auto* row=reinterpret_cast<uint32_t*>(colors+j*pitch);
            const auto* coverage=alpha+j*stride;
            const double y=(j+.5)*pixel;
            current[from]=1.f;
            for(int i=from;i<end;++i) {
                if(!coverage[i]) {current[i+1]=1.f;continue;}
                const double opacity=coverage[i]/255.;
                const auto under=row[i];
                double x=(i+.5)*pixel;
                double dx=(x-center.x)/34., dy=(y-center.y)/36.;
                double face=1.-playphraseme::range(dx*dx+dy*dy,.75,2.8);
                double key=playphraseme::unit(1.-.36*(dx+.78*dy)-.39*(dx*dx+dy*dy));
                double rim=.67*previous[i+1]+.33*previous[i];
                current[i+1]=1.-opacity+opacity*falloff*rim;
                double t=playphraseme::lerp(.63-.22*y/360.,key,face);
                double low=playphraseme::range(y,275,332);
                double value=(upper?1.:.87)*t + .34*rim*(1.-.61*face) - .18*low;
                double weight=std::clamp(value,0.,1.);
                // The far hand folds behind the forearm during the
                // transfer of weight. A soft shadow crosses only the
                // exposed finger ends and clears on the extension.
                double occlusion=0.;
                if(!upper && drawing>=5419 && drawing<=5422) {
                    double start=drawing<=5420?381.:390.;
                    occlusion=playphraseme::range(x,start,start+(drawing<=5420?7.:11.))*
                              playphraseme::range(y,302.,309.)*
                              (1.-playphraseme::range(y,316.,321.));
                }
                double l=191.+61.*weight - (drawing>5420?96.:98.)*occlusion + rounding(i,j);
                auto paint=[&](double target,int bit){
                    return sample(playphraseme::lerp((under>>bit)&255,target,opacity))<<bit;
                };
                row[i]=0xff000000 | paint(l+11.,16) | paint(l-5.,8) | paint(l-39.+7.*low,0);
            }
            std::swap(previous,current);
        }
        cairo_surface_mark_dirty(print.surface);
    }
};
} // namespace first_strikes
