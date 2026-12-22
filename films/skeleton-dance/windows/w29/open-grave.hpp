#pragma once
#include "../../../../engine/scene.hpp"

// Static open position shared at 7587/7588. The incoming slab is
// already lifted. All coordinates are local to the last camera stop.
namespace runhome {
using namespace playphraseme;

struct OpenGrave : Brush {
    bool flat;
    static constexpr Color pen = 0x110c22;
    explicit OpenGrave(cairo_t* ctx, bool unlit) : Brush(ctx), flat(unlit) {}

    void face(Color grey, Color sunlit, Color shadow, Point from, Point to, double width=1.36) {
        if (flat) return fillEdge(grey,width,0x212121);
        Gradient g(from.x,from.y,to.x,to.y);
        g.at(0,sunlit); g.at(1,shadow);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(g.p,CAIRO_DITHER_GOOD);
#endif
        fillEdge(g,width,pen);
    }

    void marker() {
        move(12,333); line(-10,333); line(-10,201); line(-3,204); line(14,205);
        curve(15,244,16,278,12,333);
        face(0x494949,0x625275,0x30263e,{0,199},{8,336});
        move(12,333); curve(16,278,15,244,14,205); line(48,194);
        curve(48,205,50,223,47,230); curve(45,244,48,287,47,300); close();
        face(0xaaaaaa,0xe3c6ac,0x907989,{45,210},{25,331});
        move(14,205); line(-5,204); curve(4,201,20,190,29,192);
        curve(34,192,43,193,48,194); curve(39,196,23,204,14,205);
        face(0xd7d7d7,0xffebca,0xccac99,{27,191},{36,216});
        move(47,230); curve(42,237,37,252,33,257); curve(30,260,21,264,23,269);
        curve(27,277,19,284,19,291); line(17,301); stroke(1.21,flat?0x333333:0x322239);
    }

    void outside() { move(12,334); curve(98,337,184,338,270,337); }
    void inside() { move(27,327); curve(103.333333,329,179.666667,329,256,327); }
    void back() { curve(184,338,98,337,12,334); }

    void base() {
        outside(); line(270,350);
        curve(257,346,248,348,240,350); line(234,350); line(232,347);
        line(230,346); line(225,347); curve(223,344,207,351,203,349);
        line(192,349); line(187,348); line(185,349); line(182,346);
        line(177,345); line(170,349); line(163,347); curve(151,352,143,344,134,347);
        line(127,348); line(111,346); line(102,349); curve(87,348,69,349,59,347);
        line(53,348); line(45,345); line(35,346); line(17,343); line(-5,342); line(-5,321); close();
        face(0x393939,0x4b374f,0x21172e,{150,334},{149,352});
        marker();
        move(12,334); curve(13,331,39,303,47,299);
        curve(92,300,230,300,258,301); curve(262,306,269,327,270,337); back();
        face(0xc0c0c0,0xe7cba9,0xb58f8a,{100,295},{119,340});
        move(27,327); line(48,306); curve(101,306,222,307,250,307);
        curve(253,317,255,324,256,327); curve(179.666667,329,103.333333,329,27,327);
        face(0x353535,0x0a0820,0x33243d,{140,301},{148,342});
        poly({{27,327},{48,306},{47,327}});
        face(0x898989,0x886f70,0x513e54,{32,305},{46,328},1.05);
        poly({{250,307},{251,327},{256,327}});
        face(0x999999,0x65516a,0xbe9e8c,{241,302},{260,328},1.05);
    }

    void lid() {
        move(66,300); curve(140.333333,299,214.666667,301,289,302);
        line(290,289); curve(215.333333,287,140.666667,287,66,287); close();
        face(0x454545,0x49364a,blend(0x49364a,0x201632,.42),{66,287},{289,302},1.55);
        move(66,287); line(74,281); curve(135.333333,281,196.666667,281,258,282);
        line(290,289); curve(215.333333,287,140.666667,287,66,287); close();
        if (flat) return fillEdge(0xe6e6e6,1.43,0x161616);
        Gradient g(166,281.125,165.9375,288.125);
        g.at(0,0xe8ccaa); g.at(.39,0xf9dfbc); g.at(.79,0xf4dabc); g.at(1,0xdab69e);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(g.p,CAIRO_DITHER_GOOD);
#endif
        fillEdge(g,1.43,pen);
    }

    void lip() {
        inside(); line(270,337); back(); close();
        Gradient g(100,295,119,340);
        g.at(0,0xe7cba9); g.at(1,0xb58f8a);
        if (flat) fill(0xc0c0c0); else fill(g);
        inside(); outside(); stroke(1.36,flat?0x212121:pen);
    }
};
} // namespace runhome
