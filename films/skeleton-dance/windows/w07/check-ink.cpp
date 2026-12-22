// The projected alpha uses even-odd filling. An opening outside the body
// paints a floating island. Loose bristle roots leave a square cut in the sky.
#include "performance.hpp"
#include <iostream>

int main() try {
    dare::Score score;
    playphraseme::Sheet scratch(1,1);
    cairo_t* c=scratch.ctx;
    cairo_scale(c,6,6);
    cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
    dare::Pen pen(c);
    int drawing,start,end,expected=1590,slot=3979;
    int errors=0,strokes=0;
    while(std::cin>>drawing>>start>>end){
        if(drawing!=expected++||start!=slot||end<=start||end>4630)
            throw std::runtime_error("Wrong camera interval");
        for(;slot<end;++slot){
            playphraseme::Cue cue{slot,drawing,slot-start,end-start,false};
            for(int side=0;side<2;++side){
                const auto& cat=score[drawing].cast[side];
                dare::Gesture move(cat,score[drawing+1].cast[side],cue,side);
                cairo_new_path(c);
                pen.loop(move.bend(cat.coat));
                auto inside=[c](dare::Point p){return cairo_in_fill(c,p.x,p.y);};
                auto error=[&](const char* what,dare::Point p){
                    ++errors;
                    std::cerr<<slot<<" "<<(side?"right ":"left ")<<what<<" at "<<p.x<<","<<p.y<<"\n";
                };
                for(const auto& gap:cat.gaps){
                    for(auto p:move.bend(gap)){
                        if(!inside(p)){error("detached opening",p);break;}
                    }
                }
                for(const auto& gap:cat.gaps)pen.loop(move.bend(gap));
                for(const auto& hair:cat.hairs){
                    auto a=move.movePoint(hair.root), b=move.movePoint(hair.control);
                    auto z=move.movePoint(hair.tip), d=dare::normal(b-a)*hair.base;
                    if(!inside(a+d)||!inside(a-d))error("bare root",hair.root);
                    if(inside(z))error("buried tip",hair.tip);
                    ++strokes;
                }
            }
        }
    }
    if(expected!=1850||slot!=4630||!strokes)throw std::runtime_error("Incomplete ink check");
    scratch.check();
    if(errors)return 1;
    std::cout<<"Both coats and their openings checked through slot 4629. "
             <<strokes<<" attached strokes.\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 2;
}
