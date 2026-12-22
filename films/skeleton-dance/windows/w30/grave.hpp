#pragma once
#include "../../../../engine/scene.hpp"

// Coordinates are those of the registered open grave on drawing 7588.
// During the approach translate the entire construction with the set.
namespace lastbone {
using namespace playphraseme;

struct Edge {
    double x, y, a, b, end, z;
    Point left() const { return {x,y}; }
    Point right() const { return {end,z}; }
    Point first() const { return {lerp(x,end,.33333333),a}; }
    Point last() const { return {lerp(x,end,.66666667),b}; }
    void forward(Brush& p) const { p.b(first(),last(),right()); }
    void back(Brush& p) const { p.b(last(),first(),left()); }
    Edge between(const Edge& other, double t) const {
        return {lerp(x,other.x,t),lerp(y,other.y,t),lerp(a,other.a,t),
                lerp(b,other.b,t),lerp(end,other.end,t),lerp(z,other.z,t)};
    }
};

struct Stone {
    int drawing;
    Edge far, bevel, sole;
    double bend, swell;
};

// Keep three edges, not just an offset of the silhouette. In the first lift
// the top plane becomes visible, the foot of the marker remains rooted,
// and the mouth of the grave stretches independently of the cover.
inline Stone weight(double pose) {
    static constexpr Stone lifted{
        7588, {74,281,281,281,258,282}, {66,287,287,287,290,289},
        {66,300,299,301,289,302},0,0};
    static constexpr Stone shut{
        7617, {51,285,286,285,266,286}, {18,314,318,317,279,316},
        {18,330,330,331,281,332},0,0};
    static constexpr Stone bowed{
        7613, {54,274,304,313,255,269}, {28,298,338,348,280,296},
        {20,312,350,363,287,310},1,.55};
    static constexpr Stone raised{
        7709, {48,286,273,256,248,247}, {13,317,302,278,264,269},
        {13,333,320,295,266,285},0,0};
    static constexpr Stone frames[] = {
        lifted, {7597,lifted.far,lifted.bevel,lifted.sole,0,0},
        {7599, {85,255,244,245,266,259}, {65,267,253,253,287,272},
               {66,281,269,268,283,285},0,.66},
        {7601, {83,223,205,203,267,232}, {62,244,217,216,286,251},
               {67,259,232,232,280,264},0,1},
        {7603, {80,195,169,168,275,208}, {61,223,185,183,286,230},
               {67,237,200,198,279,243},0,1},
        {7605, {74,174,136,135,279,181}, {58,210,161,160,283,214},
               {65,221,177,177,276,224},0,.47},
        {7607, {60,194,165,163,283,199}, {42,226,192,192,289,232},
               {48,239,207,207,280,245},0,0},
        {7609, {48,222,210,210,281,223}, {33,251,244,244,295,252},
               {35,267,258,258,292,268},0,0},
        {7611, {53,246,260,264,263,245}, {32,270,290,292,285,270},
               {27,288,310,312,291,289},0,0},
        bowed,
        {7615, {52,280,296,297,260,277}, {25,307,329,329,280,307},
               {22,324,344,343,283,324},.38,.33},
        shut, {7660,shut.far,shut.bevel,shut.sole,0,0},
        {7661,bowed.far,bowed.bevel,bowed.sole,1,.55},
        {7702,bowed.far,bowed.bevel,bowed.sole,1,.55},
        {7703, {49,286,283,278,264,274}, {18,315,315,305,278,304},
               {18,331,329,322,279,321},0,0},
        {7705, {48,286,280,269,264,262}, {15,316,308,299,278,290},
               {16,332,324,316,280,307},0,0},
        {7707, {48,286,277,263,256,253}, {14,317,304,293,272,279},
               {15,333,319,310,274,296},0,0},
        raised, {7769,raised.far,raised.bevel,raised.sole,0,0},
        {7770, {47,286,274,262,256,254}, {15,315,305,295,274,279},
               {16,331,321,312,276,296},0,0},
        {7771, {48,287,279,270,263,264}, {15,316,309,299,277,292},
               {16,332,325,316,280,309},0,0},
        {7772, {49,286,283,280,266,275}, {18,316,312,307,279,303},
               {18,332,329,323,281,320},0,0},
        {7773,shut.far,shut.bevel,shut.sole,0,0}
    };
    if (pose<=lifted.drawing) return lifted;
    const Stone* a=frames;
    for (auto& b: frames) {
        if (pose < b.drawing) {
            double f=unit(pose-b.drawing+1);
            return {a->drawing,a->far.between(b.far,f),a->bevel.between(b.bevel,f),
                    a->sole.between(b.sole,f),lerp(a->bend,b.bend,f),lerp(a->swell,b.swell,f)};
        }
        a=&b;
    }
    return shut;
}

struct Grave : Brush {
    Stone block;
    bool flat;
    static constexpr Color lineInk=0x110c22;
    explicit Grave(cairo_t* ctx,double pose=7588,bool monochrome=false)
        :Brush(ctx),block(weight(pose)),flat(monochrome) {}

    void plane(Color grey, Color light, Color shade, Point a, Point b, double width=1.36) {
        if (flat) return fillEdge(grey,width,0x212121);
        Gradient g(a.x,a.y,b.x,b.y);
        g.at(0,light); g.at(1,shade);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(g.p,CAIRO_DITHER_GOOD);
#endif
        fillEdge(g,width,lineInk);
    }

    void monument() {
        double f=block.bend;
        auto p=[f](double x,double y,double x1,double y1) {
            return Point{lerp(x,x1,f),lerp(y,y1,f)};
        };
        Point heel{12,333},corner=p(14,205,32,225),cap=p(48,194,70,209);
        Point pivot=p(47,300,43,283),chip=p(47,230,54,236);
        // Broken western edge and the narrow, front-facing lip of the cap.
        m(heel); l({-10,333}); l({-10,201+25*f});
        l(p(-3,204,7,212)); l(corner);
        b(p(15,244,16,252),p(16,278,8,300),heel);
        plane(0x494949,0x625275,0x30263e,{0,199},{8,336});
        m(heel);
        b(p(16,278,8,300),p(15,244,16,252),corner);
        l(cap);
        b(p(48,205,64,219),p(50,223,58,229),chip);
        b(p(45,244,46,252),p(48,287,43,270),pivot); close();
        plane(0xaaaaaa,0xe3c6ac,0x907989,{45,210},{25,331});
        m(corner); l(p(-5,204,6,212));
        b(p(4,201,18,206),p(20,190,38,200),p(29,192,49,197));
        b(p(34,192,56,198),p(43,193,67,203),cap);
        b(p(39,196,60,214),p(23,204,43,221),corner);
        plane(0xd7d7d7,0xffebca,0xccac99,{27,191},{36,216});
        m(chip);
        b(p(42,237,50,239),p(37,252,41,263),p(33,257,35,264));
        b(p(30,260,28,265),p(21,264,25,265),p(23,269,20,276));
        b(p(27,277,29,270),p(19,284,23,288),p(19,291,20,289));
        l(p(17,301,16,295)); stroke(1.21,flat?0x333333:0x322239);
        if (f>0) {
            oval(chip.x-1,chip.y-1,2.15*f,2.7*f,-18);
            stroke(1.12,flat?0x313131:lineInk,f);
        }
    }

    Edge nearEdge(bool inside) const {
        double s=block.swell;
        if (inside) return {27,327,329+s*10,329+s*11,256+8*s,327+s*4};
        return {12,334+s,337+s*14,338+s*12,270+6*s,337+s*2};
    }
    void base() {
        Layer keep(c);
        double s=block.swell;
        auto outer=nearEdge(false),inner=nearEdge(true);
        m(outer.left()); outer.forward(*this);
        l({270+2*s,350+4*s});
        // Scalloped turf cuts into the underside. Preserve the larger notch
        // just right of the middle and the short separate nick by the toe.
        auto grass=[&](double x,double y){return Point{x,y+s*(4+4*bell(x,145,95))};};
        b(grass(257,346),grass(248,348),grass(240,350));
        l(grass(234,350)); l(grass(232,347)); l(grass(230,346)); l(grass(225,347));
        b(grass(223,344),grass(207,351),grass(203,349));
        l(grass(192,349)); l(grass(187,348)); l(grass(185,349)); l(grass(182,346));
        l(grass(177,345)); l(grass(170,349)); l(grass(163,347));
        b(grass(151,352),grass(143,344),grass(134,347));
        l(grass(127,348)); l(grass(111,346)); l(grass(102,349));
        b(grass(87,348),grass(69,349),grass(59,347));
        l(grass(53,348)); l(grass(45,345)); l(grass(35,346));
        l(grass(17,343)); l({-5,342}); l({-5,321}); close();
        plane(0x393939,0x4b374f,0x21172e,{150,334},{149,352});
        monument();
        double y=299-7*s;
        m(outer.left());
        b({13,331},{39,303},{47,y});
        b({92,300-15*s+27*block.bend},{230,300-15*s+27*block.bend},{258+5*s,y+2});
        b({262+12*s,306},{269+12*s,327},outer.right()); outer.back(*this);
        plane(0xc0c0c0,0xe7cba9,0xb58f8a,{100,295},{119,340});
        m(inner.left()); l({48,306-s*6});
        b({101,306-s*14+26*block.bend},{222,307-s*18+26*block.bend},{250+8*s,307-9*s});
        b({253+10*s,317},{255+10*s,324},inner.right()); inner.back(*this);
        plane(0x353535,0x0a0820,0x33243d,{140,301},{148,342});
        poly({{27,327},{48,306-6*s},{47,327+2*s}});
        plane(0x898989,0x886f70,0x513e54,{32,305},{46,328},1.05);
        poly({{250+8*s,307-9*s},{251+8*s,327+4*s},inner.right()});
        plane(0x999999,0x65516a,0xbe9e8c,{241,302},{260,328},1.05);
    }

    void lip() {
        Layer keep(c);
        auto inner=nearEdge(true),outer=nearEdge(false);
        m(inner.left()); inner.forward(*this);
        l(outer.right()); outer.back(*this); close();
        Gradient g(100,295,119,340);
        g.at(0,0xe7cba9); g.at(1,0xb58f8a);
        if(flat) fill(0xc0c0c0); else fill(g);
        m(inner.left()); inner.forward(*this);
        m(outer.left()); outer.forward(*this);
        stroke(1.36,flat?0x212121:lineInk);
    }

    void lid() {
        Layer keep(c);
        auto& a=block.far; auto& b=block.bevel; auto& e=block.sole;
        m(e.left()); e.forward(*this); l(b.right()); b.back(*this); close();
        double dark=std::max(block.bend,unit((b.y-289)/27));
        Color side=blend(0x9a8390,0x574255,dark);
        double lift=unit((289-b.z)/52.);
        if (block.drawing<7601) side=blend(0x49364a,side,lift);
        plane(0x454545,side,blend(side,0x201632,.42),b.left(),e.right(),1.55);
        m(b.left()); l(a.left()); a.forward(*this);
        l(b.right()); b.back(*this); close();
        // A continuous wash parallel to the moving front face.
        Point start{(a.x+a.end)*.5,(a.y+3*(a.a+a.b)+a.z)/8};
        double slope=(b.z-b.y)/(b.end-b.x);
        double depth=std::max(7.,(b.y+3*(b.a+b.b)+b.z)/8-start.y);
        Point end{start.x-slope*depth,start.y+depth};
        if(flat) fillEdge(0xe6e6e6,1.43,0x161616);
        else {
            Gradient g(start.x,start.y,end.x,end.y);
            g.at(0,0xe8ccaa);g.at(.39,0xf9dfbc);g.at(.79,0xf4dabc);g.at(1,0xdab69e);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
            cairo_pattern_set_dither(g.p,CAIRO_DITHER_GOOD);
#endif
            fillEdge(g,1.43,lineInk);
        }
    }
};
} // namespace lastbone
