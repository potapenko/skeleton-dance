// Source-level tests for the articulated player. Run before encoding.
// Emit camera-space sample points to check again in the actual H.264 file.
#include "performers.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>

namespace {
using namespace quartet;
Point mean(const Path& p){
    Point q{0.,0.};
    if(p.empty())throw std::logic_error("Empty landmark");
    for(auto v:p)q=q+v;
    return q*(1./p.size());
}

struct Trial {
    Cast cast;
    Sheet plate{976,720};
    int failures=0,edge=0,checks=0;
    Trial(){cairo_scale(plate.ctx,2.,2.);}
    void separation(const Cue& cue,int j,const char* problem,Point at){
        ++failures;
        if(failures<=24)
            std::cerr<<cue.globalFrame<<" dancer "<<j+1<<" "<<problem
                     <<" ("<<at.x<<","<<at.y<<")\n";
    }
    // The first high step leaves a visible foot with its knee off screen.
    // Only an island reaching the relevant edge is a possible continuation.
    void components(const Cue& cue,int dancer){
        const int w=plate.width,h=plate.height;
        auto bytes=plate.data();
        auto visible=[&](int ix){return bytes[ix*4+3]>=96;};
        struct Piece{int area=0;bool border=false;Point origin{};};
        std::vector<Piece> islands;
        std::vector<int> open;
        auto visit=[&](int index){
            if(!visible(index))return;
            bytes[index*4+3]=0;
            open.push_back(index);
        };
        for(int i=0;i<w*h;++i){
            if(!visible(i))continue;
            Piece current{0,false,{(i%w)/2.,(i/w)/2.}};
            visit(i);
            while(!open.empty()){
                int a=open.back();
                open.pop_back();
                int x=a%w,y=a/w;
                ++current.area;
                if((x==0&&dancer==0)||(x==w-1&&dancer==3))current.border=true;
                for(int b=std::max(0,y-1);b<=std::min(h-1,y+1);++b){
                    for(int col=std::max(0,x-1);col<=std::min(w-1,x+1);++col)
                        visit(b*w+col);
                }
            }
            if(current.area>=14)islands.push_back(current);
        }
        cairo_surface_mark_dirty(plate.surface);
        if(islands.empty()){
            separation(cue,dancer,"missing subject",{});
            return;
        }
        auto main=std::max_element(islands.begin(),islands.end(),
                                   [](auto a,auto b){return a.area<b.area;});
        for(auto& component:islands){
            if(&component==&*main)continue;
            if(component.border&&main->border)++edge;
            else separation(cue,dancer,"detached part",component.origin);
        }
    }
    void inspect(const Cue& cue,int j){
        cairo_set_operator(plate.ctx,CAIRO_OPERATOR_CLEAR);
        cairo_paint(plate.ctx);
        cairo_set_operator(plate.ctx,CAIRO_OPERATOR_OVER);
        Performer view(plate.ctx,cast.data,cue,j,true);
        // Check every control station before clipping. Also catches a
        // spurious line that happens to land off the edge of the picture.
        for(int part:{100,101,150,151,200,201,250,251}){
            const int root=view.parent(part);
            const auto start=view.hinge(root);
            const auto leg=view.hinge(root+1)-start;
            for(auto v:view.path(part)){
                const Point p=v-start;
                double t=std::clamp((p.x*leg.x+p.y*leg.y)/
                                    std::max(.001,leg.x*leg.x+leg.y*leg.y),0.,1.);
                // The original guide permits seven units of shaft bow,
                // four and a half of flare and a subpixel sampling fringe.
                if(magnitude(p-leg*t)>12.){
                    separation(cue,j,"shaft outside its joints",v);
                    break;
                }
            }
        }
        // Test the root without the hand, other leg or ribs. They can
        // close a gap in the whole silhouette and hide a missing hip link.
        for(int part:{200,250}){
            auto* ctx=plate.ctx;
            cairo_push_group_with_content(ctx,CAIRO_CONTENT_ALPHA);
            view.basin();
            view.under(part+2,1.25);
            cairo_pattern_t* coverage=cairo_pop_group(ctx);
            cairo_surface_t* image=nullptr;
            if(cairo_pattern_get_surface(coverage,&image)!=CAIRO_STATUS_SUCCESS)
                throw std::runtime_error("Missing hip observation");
            cairo_surface_flush(image);
            auto* data=cairo_image_surface_get_data(image);
            const int stride=cairo_image_surface_get_stride(image);
            auto a=view.hinge(view.parent(part));
            auto body=view.path(50);
            Point b=body.front();
            for(auto v:body)if(magnitude(v-a)<magnitude(b-a))b=v;
            for(int sample=0;sample<=16;++sample){
                auto pt=mix(a,b,sample/16.);
                int x=int(2*pt.x),y=int(2*pt.y);
                if(x<0||y<0||x>=plate.width||y>=plate.height)continue;
                if(data[y*stride+x]<80){
                    separation(cue,j,"uncovered hip",pt);
                    break;
                }
            }
            cairo_pattern_destroy(coverage);
        }
        view.play();
        auto eyes=mix(mean(view.path(1)),mean(view.path(2)),.5);
        auto p=view.path(0);
        auto chin=mean(view.path(4));
        std::cout<<cue.globalFrame<<' '<<cue.drawing<<' '<<j;
        auto report=[](Point a){std::cout<<' '<<a.x<<' '<<a.y;};
        report(mix(eyes,p[0],.5));
        report(mean(view.path(1)));report(mean(view.path(2)));report(mean(view.path(3)));
        report(mix(chin,p[42],.53));
        report(mean(view.path(21)));
        report(mean(view.path(50)));
        for(int id:{100,150,200,250}){
            report(view.hinge(view.parent(id)+1));
            report(view.hinge(view.parent(id)+2));
        }
        std::cout<<'\n';
        components(cue,j);
        ++checks;
    }
    void run(){
        int frame=9947;
        for(int d=3975;d<4334;++d){
            int span=cast.data.span(d);
            for(int i=0;i<span;++i){
                Cue c{frame++,d,i,span,false};
                for(int j=0;j<4;++j)inspect(c,j);
            }
        }
        if(frame!=10846||checks!=3596)throw std::runtime_error("Coverage error");
        std::cerr<<checks<<" actor projections, "<<edge<<" edge returns, "<<failures<<" breaks\n";
    }
};
}
int main() try{
    Trial test;
    std::cout<<std::fixed<<std::setprecision(3);
    test.run();
    return test.failures!=0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
