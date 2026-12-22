#pragma once
#include "book.hpp"

namespace split {
// The boundary is the photographed edge of the ivory. Put the ink
// outside it. A centred stroke would erase half of a narrow fingertip.
struct Enamel : playphraseme::Brush {
    using Color=kvakva::Color;
    using Gradient=kvakva::Gradient;
    static constexpr Color dusk=0x0a0820,lit=0xfff0ce,shade=0xddc99f;
    const bool flat;
    Enamel(cairo_t* ctx,bool mono):Brush(ctx),flat(mono){}
    static void dither(Gradient& g){
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(g.p,CAIRO_DITHER_BEST);
#else
        (void)g;
#endif
    }
    void ink(double width) {
        if(width<=0)return;
        cairo_set_line_width(c,width*2);
        color(flat?0x121212:dusk);
        cairo_stroke_preserve(c);
    }
    void glaze(Point pole,double radius,double edge=1.47) {
        ink(edge);
        if(flat){fill(0xe2e2e2);return;}
        Gradient g(pole.x,pole.y,radius);
        g.at(0,0xfff9e2);g.at(.37,lit);g.at(.77,shade);g.at(1,0xc3b19b);
        dither(g);
        fill(g);
    }
    void round(Point centre,double width,double height,double turn=0,double edge=1.4){
        oval(centre.x,centre.y,width,height,turn);
        glaze(centre+Point{-.25*width,-.33*height},1.9*std::max(width,height),edge);
    }
    void path(const Path& q) {
        // Neighbouring tangents share the knot. Stop the tangent where
        // a stroke comes to a point (cheek, tooth, rib or a socket).
        const int n=int(q.size());
        if(n<3)return;
        auto tangent=[&](int j) {
            const auto a=q[j]-q[(j+n-1)%n],b=q[(j+1)%n]-q[j];
            const double len=std::min(mag(a),mag(b));
            double turn=innerProduct(a,b)/std::max(1e-7,mag(a)*mag(b));
            double strength=std::clamp((turn+.06)*1.4,0.,1.);
            return (a+b)*(strength*len/(3*std::max(1e-7,mag(a+b))));
        };
        m(q.front());
        for(int i=0;i<n;++i){
            int j=(i+1)%n;
            b(q[i]+tangent(i),q[j]-tangent(j),q[j]);
        }
        close();
    }
    // A single ribbon has two independent rails in the drawing plane.
    // Keep a rounded cap inside the joint and make the entire stroke
    // before shading it, so no crosswise strokes show in the highlight.
    template<std::size_t N>
    void ribbon(const std::array<Point,N>& axis,const std::array<double,N>& width,
                double edge,double roll=1.,bool heel=false) {
        Path q(2*N);
        for(unsigned j=0;j<N;++j){
            Point d=normal(axis[std::min<unsigned>(N-1,j+1)]-axis[j?j-1:0]);
            q[j]=axis[j]+d*width[j];
            q[2*N-1-j]=axis[j]-d*width[j];
        }
        if(heel){
            // Keep the heel continuous with the sliding rail even when
            // it is almost parallel to the ground at full extension.
            const auto e=axis.back();
            // End the two rails independently. On the open split
            // the inner one reaches the cuff several knots earlier.
            unsigned a=N-2,b=N-2;
            while(a>1 && q[a].y>e.y-1.35)--a;
            while(b>1 && q[2*N-1-b].y>e.y-1.35)--b;
            Path shoe;
            shoe.insert(shoe.end(),q.begin(),q.begin()+a+1);
            shoe.push_back(e+Point{-8.1,-.61});
            shoe.push_back(e+Point{-8.8,1.54});
            shoe.push_back(e+Point{-5.,3.15});
            shoe.push_back(e+Point{5.,3.15});
            shoe.push_back(e+Point{8.8,1.54});
            shoe.push_back(e+Point{8.1,-.61});
            shoe.insert(shoe.end(),q.begin()+2*N-1-b,q.end());
            path(shoe);
        }else path(q);
        ink(edge);
        if(flat){fill(0xe2e2e2);return;}
        auto centre=axis[N/2],d=normal(axis.back()-axis.front());
        if(innerProduct(d,Point{-1,-1})<0)d=d*(-1);
        auto offset=d*(width[N/2]*roll);
        Gradient g(centre.x-offset.x,centre.y-offset.y,centre.x+offset.x,centre.y+offset.y);
        g.at(0,0xd7c5a6);g.at(.43,0xf3dfbb);g.at(.83,lit);g.at(1,0xfff6db);
        dither(g);fill(g);
    }
};
} // namespace split
