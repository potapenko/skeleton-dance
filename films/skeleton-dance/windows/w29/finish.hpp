#pragma once
#include "motion.hpp"

namespace runhome {
using namespace playphraseme;

// Very close fingers can share an outside contour. Preserve the pen
// between them even where the resolution of the original is one pixel.
struct Dividers : Brush {
    const Gesture &moveWith;
    int solo;
    Color color;
    Dividers(cairo_t* c,const Gesture& motion,int who,Color ink)
        :Brush(c),moveWith(motion),solo(who),color(ink){}
    void line(int who,Point p,Point v,Point w,Point q,double width) {
        if(solo && who!=solo)return;
        m(moveWith.point(p)); b(moveWith.point(v),moveWith.point(w),moveWith.point(q));
        stroke(width,color);
    }
    void apply() {
        const auto key=moveWith.key().key;
        if(key==7281) {
            line(1,{45.8,131.4},{46,122},{54.6,111.1},{58.7,106.4},1.04);
            line(1,{50.3,132},{53,122.2},{57.4,117.4},{61.1,111},1.13);
            line(2,{159.1,116.7},{161,108.5},{167,104.2},{172.9,97.4},.96);
            line(2,{162.4,118.4},{164,113.4},{169.3,106.5},{172.3,102.6},.93);
            line(3,{310.3,117.7},{307.1,110.5},{304,104.6},{300.6,98.1},.97);
            line(3,{313,116},{311.6,111.4},{308.2,104.3},{305.6,100.2},.84);
            line(4,{421.2,130.1},{419.4,120},{416,111},{412.6,106.5},1.16);
            line(4,{425.3,128.5},{424,118.8},{420.8,112.4},{418.6,107},1.);
            line(1,{30,329.3},{35,327.1},{49,325.6},{58,326.8},.91);
            line(2,{135,280.1},{141,278.3},{150,278},{155,279.1},.88);
            line(2,{198,279.9},{205,278.9},{211,280.4},{216,282.2},.93);
            line(3,{252,284.1},{257,281.7},{265,279.9},{272,280.6},.81);
            line(3,{314,278.2},{322,276.9},{331,277.5},{337,279.6},.81);
            line(4,{413,326},{420,325},{433,325.4},{440,328},.96);
        }
        if(key==7237) {
            line(1,{32,331},{38,329.2},{46,326.8},{57,328.5},.93);
            line(2,{133,283},{141,279},{146,279.6},{154,280.7},.91);
            line(2,{197,282.6},{204,281.5},{212,283},{217,285.7},.91);
            line(3,{251,286},{259,281.9},{263,281.7},{271,282.5},.88);
            line(3,{314,280.8},{323,279.4},{331,279.2},{334,281},.89);
            line(4,{412,328.3},{421,326.9},{435,329.4},{439,331},.88);
        }
    }
};
} // namespace runhome
