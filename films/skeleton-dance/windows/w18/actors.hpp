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
    // The inspection projector can isolate either contribution to the
    // visible ink. Keep the ivory on top in both views.
    enum class View { lit, flat, roles, plate, stroke, bone };

    void paint(cairo_t *ctx, const Cue& cue, View view=View::lit, unsigned actors=15) const {
        Layer layer(ctx);
        Brush pen(ctx);
        int n=cue.drawing;
        double t=book[n].pose==book[n+1].pose ? 0. : cue.phase();
        // At 10847 the wrists lift clear of the knees. A connected drawing
        // pulled in both directions would stretch the dark webs. Use the
        // separated contours, carried back to the half-step by the joints.
        // The far skull and shoulder emerge from behind a nearer back
        // several times around the ring. Some visits span three frames.
        // Choose the exposed pair of outlines as soon as the two heads
        // separate, and keep them until the contact on the reverse turn.
        auto turn=[&](int a,int b) {
            return book[n].pose==book[a].pose && book[n+1].pose==book[b].pose;
        };
        // At 11495 the descending forearm is uncovered between the figures.
        bool arriving=t>.5 || (t==.5 && (n==4334 || n==4593 || turn(4372,4373)));
        if (t>0.) {
            if (turn(4368,4369) || turn(4374,4375) || turn(4381,4380)) arriving=true;
            if (turn(4369,4368) || turn(4375,4374) || turn(4380,4381)) arriving=false;
        }
        // At the release the two forearms cross in front of the far
        // skull. Keep that skull occluded until its face comes clear.
        // The opposite wrist has already emerged from the crossing.
        auto exposed=[&](int slot) {
            if (n==4428 && t>0.) return slot==2 || (slot==3 && t>.5);
            if (n==4429 && t>0.) return slot!=0;
            return arriving;
        };
        enum Pass { plate, stroke, ivory };
        auto paintPart=[&](int slot,Pass pass) {
            if (pass==plate && (view==View::stroke || view==View::bone)) return;
            if (pass==stroke && (view==View::plate || view==View::bone)) return;
            bool next=exposed(slot);
            int key=n+next, other=n+!next;
            double phase=next ? 1.-t : t;
            const auto& page=book[key];
            const auto& pose=book.pose(key);
            int id=identity(slot,page);
            if (!(actors & (1u<<id))) return;
            Motion move(book,key,other,id,phase);
            trace(pen,pass==plate?pose.ink:pose.ivory,slot,page,move);
            pen.color(view==View::lit ? 0x0a0820 : 0x101010);
            if (pass==stroke) {
                // The fill covers the inner half. Leave just under
                // one camera unit outside a digit or a returning toe.
                cairo_set_line_width(ctx,1.9);
                cairo_stroke(ctx);
            } else if (pass==ivory) {
                if (view==View::roles) {
                    constexpr Color cast[]={0xf58e60,0x81def8,0xbdf584,0xec9be6};
                    pen.fill(cast[id]);
                } else if (view==View::lit) {
                    Point skull=mix(move.from[0],move.to[0],phase);
                    illuminate(pen,skull);
                } else pen.fill(0xd3d3d3);
            } else cairo_fill(ctx);
        };
        // An original drawing has one continuous covering line.
        // Moving layers can cross between drawings. Let the nearer
        // silhouette separate the two skulls at a moving overlap.
        constexpr int depth[]={1,2,0,3};
        if (t>0.) {
            for (int slot : depth)
                for (Pass pass : {plate,stroke,ivory}) paintPart(slot,pass);
        } else {
            for (Pass pass : {plate,stroke,ivory})
                for (int slot : depth) paintPart(slot,pass);
        }
    }
};
} // namespace quartet
