#pragma once
#include "motion.hpp"

namespace quartet {

class Dancers {
    Book book;

    // Interpolate a measured loop with cubic arcs. Limit both handles by
    // the shorter incident edge, down to zero at the tips of a sharp notch.
    static Point handle(Point a, Point b, Point c) {
        Point left=b-a,right=c-b;
        double l=std::sqrt(length2(left)), r=std::sqrt(length2(right));
        if (std::min(l,r)<.001) return {0,0};
        double turn=unit(1.+dot2(left,right)/(l*r));
        return (left*(1./l)+right*(1./r))*(turn*std::min(l,r)/6.);
    }

    static void trace(Brush& pen, const std::vector<Curve>& group, int slot,
                      const Exposure& page, const Motion& move) {
        std::vector<Point> v;
        for (auto& loop : group) if (loop.actor==slot) {
            v.clear();
            for (Point p : loop.knots) v.push_back(move(page.camera(p)));
            size_t count=v.size();
            pen.m(v[0]);
            auto tangent=handle(v.back(),v[0],v[1]);
            for (size_t i=0;i<count;i++) {
                Point p=v[i], q=v[(i+1)%count];
                Point next=handle(p,q,v[(i+2)%count]);
                pen.b(p+tangent,q-next,q);
                tangent=next;
            }
            pen.close();
        }
    }
    // Illuminate the vector coverage once. An exposed lower edge catches
    // cooler light than the centre of the same piece of bone. Keep one
    // incident field across the cheek, teeth and lower jaw.
    static void illuminate(Brush& pen, Point skull) {
        auto c=pen.c;
        double l,t,r,b;
        cairo_path_extents(c,&l,&t,&r,&b);
        cairo_path_t *shape=cairo_copy_path(c);
        cairo_new_path(c);
        Layer bound(c);
        cairo_rectangle(c,l-2,t-2,r-l+4,b-t+4);
        cairo_clip(c);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        cairo_append_path(c,shape);
        cairo_path_destroy(shape);
        pen.fill(0xffffff);
        auto coverage=cairo_pop_group(c);
        Gradient moon(skull.x-5,skull.y-10,213);
        moon.at(0,0xfffae3);
        moon.at(.13,0xfff0ce);
        moon.at(.21,0xf2dbb5);
        moon.at(.43,0xf9e6c2);
        moon.at(.74,0xe7d2ac);
        moon.at(1,0xddc99f);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(moon.p,CAIRO_DITHER_BEST);
#endif
        cairo_set_source(c,moon.p);
        cairo_mask(c,coverage);
        pen.innerLight(coverage,{-0.55,-1.35},0x695777,.86);
        cairo_pattern_destroy(coverage);
    }
public:
    // view 0 is the print, 1 is unlit, 2 displays identity for the inspection.
    void paint(cairo_t *ctx, const Cue& cue, int view=0, unsigned actors=15) const {
        Layer layer(ctx);
        Brush pen(ctx);
        int n=cue.drawing;
        double t=book[n].pose==book[n+1].pose ? 0. : cue.phase();
        // A change of profile (notably the last far socket) is an exposure
        // switch. The hand and weight are still moving on the 60 Hz clock.
        // At the exit the descending forearm is uncovered between the
        // two figures. Use the arriving contour at that shared half step.
        bool arriving=t>.5 || (t==.5 && n==4593);
        int key=n+arriving, other=n+!arriving;
        double phase=arriving ? 1.-t : t;
        const auto& page=book[key];
        const auto& pose=book.pose(key);
        for (int pass : {0,1,2}) {
            for (int slot : {1,2,0,3}) {
                int id=identity(slot,page);
                if (!(actors & (1u<<id))) continue;
                Motion move(book,key,other,id,phase);
                trace(pen,pass?pose.ivory:pose.ink,slot,page,move);
                pen.color(view ? 0x101010 : 0x0a0820);
                if (pass==1) {
                    cairo_set_line_width(ctx,2.55);
                    cairo_stroke(ctx);
                } else if (pass==2) {
                    if (view==1) pen.fill(0xd3d3d3);
                    else if (view==2) {
                        constexpr Color cast[]={0xf58e60,0x81def8,0xbdf584,0xec9be6};
                        pen.fill(cast[id]);
                    } else {
                        Point skull=mix(move.from[0],move.to[0],phase);
                        illuminate(pen,skull);
                    }
                } else cairo_fill(ctx);
            }
        }
    }
};
} // namespace quartet
