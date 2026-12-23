#pragma once
#include "tablet.hpp"
#include "../../films/skeleton-dance/windows/w18/actors.hpp"

namespace quartet {
// A line where the camera ended the drawing is not an edge of bone.
// Use a complete neighbouring drawing on the ascent and on the return.
// Keep each measured joint, depth order, tangents and incident light.
class HighStep : public Dancers {
    Book pages;
    // Interpolate a measured loop with cubic arcs. Limit both handles by
    // the shorter incident edge, down to zero at the tips of a sharp notch.
    static Point handle(Point a, Point b, Point c) {
        Point left=b-a,right=c-b;
        double l=std::sqrt(length2(left)), r=std::sqrt(length2(right));
        if (std::min(l,r)<.001) return {0,0};
        double turn=unit(1.+dot2(left,right)/(l*r));
        return (left*(1./l)+right*(1./r))*(turn*std::min(l,r)/6.);
    }

    // Recover only the missing crest. The opposite exposure supplies
    // the arc above the moving chord, in the same geometric phase as
    // the rest of this pose. Leave the jaw, arms, ribs and legs on
    // their own outlines. In particular the knees can cross a beat
    // before either hand moves from the shoulder.
    using Outline=std::vector<Point>;
    static Outline crown(const std::vector<Curve>& other,int slot,
                         const Exposure& page,const Motion& warp,Point a,Point b,bool returning=false){
        const double level=(a.y+b.y)*.5;
        Outline best;
        double span=0.;
        auto intersect=[&](Point p,Point q){
            return mix(p,q,(level-p.y)/(q.y-p.y));
        };
        for(const auto& loop:other)if(loop.actor==slot){
            Outline path;
            for(Point p:loop.knots)path.push_back(warp(page.camera(p)));
            auto start=std::find_if(path.begin(),path.end(),[&](Point p){return p.y>=level;});
            if(start==path.end())continue;
            std::rotate(path.begin(),start,path.end());
            Outline arc;
            Point prev=path.front();
            for(size_t i=1;i<=path.size();++i){
                Point p=path[i%path.size()];
                if(p.y<level){
                    if(prev.y>=level)arc.push_back(intersect(prev,p));
                    arc.push_back(p);
                }else if(prev.y<level){
                    arc.push_back(intersect(prev,p));
                    double extent=std::abs(arc.back().x-arc.front().x);
                    double offset=(arc.back().x+arc.front().x-a.x-b.x)*.5;
                    if(extent>span && std::abs(offset)<12.){span=extent;best=arc;}
                    arc.clear();
                }
                prev=p;
            }
        }
        if(span<6.)throw std::runtime_error("No visible arc on the neighbouring crown");
        if((best.back().x-best.front().x)*(b.x-a.x)<0.)std::reverse(best.begin(),best.end());
        const double left=best.front().x,width=best.back().x-left;
        double crest=level;
        if(returning)for(auto p:best)crest=std::min(crest,p.y);
        for(Point& p:best){
            double u=(p.x-left)/width;
            if(returning){
                // A short chord at the aperture is much narrower than
                // the crown that crosses it. Keep the photographed span
                // at the top. Ease the small horizontal correction into
                // the two visible temples, where the contours meet.
                double join=ease(unit((p.y-crest)/(level-crest)));
                double centre=(a.x+b.x)*.5;
                p.x=centre+(u-.5)*lerp(width,b.x-a.x,join);
            }else p=mix(a,b,u)+Point{0.,p.y-level};
        }
        return best;
    }
    // The four crowns on the way down are fully back in view before
    // their eyes change pose. Cut across the unbroken side walls of
    // the vault, above the sockets, instead of joining on the top row.
    static Outline returningArc(const Outline& path,const Motion& move,
                                const std::vector<Curve>& other,int slot,
                                const Exposure& neighbour,const Motion& warp){
        const auto count=path.size();
        for(size_t i=0;i<count;++i){
            auto p=path[i],q=path[(i+1)%count];
            if(p.y>.6||q.y>.6||std::abs(p.x-q.x)<9.)continue;
            double level=(move(p).y+move(q).y)*.5+4.7;
            auto vertex=[&](size_t j){return move(path[j%count]);};
            size_t a=i+count,b=a+1;
            while(a>i && vertex(a).y<level)--a;
            while(b<a+count && vertex(b).y<level)++b;
            if(b>=a+count)throw std::runtime_error("No exposed temples on the return");
            auto meet=[&](Point x,Point y){
                return mix(x,y,(level-x.y)/(y.y-x.y));
            };
            Point l=meet(vertex(a),vertex(a+1)),r=meet(vertex(b),vertex(b-1));
            auto profile=crown(other,slot,neighbour,warp,l,r,true);
            for(size_t j=b;j<=a+count;++j)profile.push_back(vertex(j));
            return profile;
        }
        return {};
    }
    static void trace(Brush& pen,const std::vector<Curve>& group,int slot,
                      const Exposure& page,const Motion& move,const std::vector<Curve>& other,
                      const Exposure& neighbour,const Motion& warp,bool returning){
        for(const auto& loop:group)if(loop.actor==slot){
            Outline origin,points;
            for(Point p:loop.knots)origin.push_back(page.camera(p));
            auto first=std::find_if(origin.begin(),origin.end(),[](Point p){return p.y>.6;});
            if(first!=origin.end())std::rotate(origin.begin(),first,origin.end());
            if(returning)points=returningArc(origin,move,other,slot,neighbour,warp);
            for(size_t j=points.empty()?0:origin.size();j<origin.size();){
                if(origin[j].y>.6){points.push_back(move(origin[j++]));continue;}
                size_t k=j+1;
                while(k<origin.size()&&origin[k].y<=.6)++k;
                Point a=move(origin[j]),b=move(origin[k-1]);
                if(std::abs(a.x-b.x)>9.){
                    auto top=crown(other,slot,neighbour,warp,a,b);
                    points.insert(points.end(),top.begin(),top.end());
                }else{
                    // The cut ends of the two narrow arms have no
                    // exposed joint beyond the edge in this position.
                    for(size_t i=j;i<k;++i)points.push_back({move(origin[i]).x,-.25});
                }
                j=k;
            }
            const auto count=points.size();
            pen.m(points[0]);
            auto tangent=handle(points.back(),points[0],points[1]);
            for(size_t i=0;i<count;++i){
                Point p=points[i],q=points[(i+1)%count];
                auto next=handle(p,q,points[(i+2)%count]);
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
    void paint(cairo_t* c,const Cue& cue)const{
        const int n=cue.drawing;
        const double t=cue.phase();
        const bool rising=n==4341 && t>.5;
        const bool falling=(n==4342 || n==4343) && t>0. && t<=.5;
        if(!rising && !falling){
            Dancers::paint(c,cue);
            return;
        }
        const int key=rising?n+1:n,other=rising?n:n+1;
        const double phase=rising?1.-t:t;
        const auto& page=pages[key];
        const auto& pose=pages.pose(key);
        Layer layer(c);
        Brush pen(c);
        for(int slot:{1,2,0,3}){
            Motion move(pages,key,other,identity(slot,page),phase);
            Motion warp(pages,other,key,identity(slot,pages[other]),1.-phase);
            const auto& adjacent=pages.pose(other);
            trace(pen,pose.ink,slot,page,move,adjacent.ink,pages[other],warp,n==4343);
            pen.fill(0x0a0820);
            trace(pen,pose.ivory,slot,page,move,adjacent.ivory,pages[other],warp,n==4343);
            pen.color(0x0a0820);
            cairo_set_line_width(c,1.9);
            cairo_stroke_preserve(c);
            illuminate(pen,mix(move.from[0],move.to[0],phase));
        }
    }
};
} // namespace quartet

#define Dancers HighStep
#define Stage ReflectingTablet
#include "../../films/skeleton-dance/windows/w18/program.hpp"
#undef Dancers
#ifndef PLAYPHRASEME_EMPTY
#undef Stage
#endif
