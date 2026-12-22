#pragma once

namespace over_the_head {

// One light for the teeth, jaw and body. Reflected light from the ground
// is weaker than the high sky. The last stop is outside the photographed view.
inline void ivory(cairo_t* c,int frame) {
    using playphraseme::Gradient;
    Gradient moon(185.,-56.,446.);
    using playphraseme::blend;
    using playphraseme::range;
    // Carry the incoming cool forehead and the lower, warmer light of
    // the quartet into the hop. At the first travelling step both partners
    // enter the more even light of the following camera position.
    double entry=1.-range(frame,11496,11527);
    double exit=range(frame,12162,12196);
    auto paint=[&](double u,unsigned held,unsigned release,unsigned pan) {
        moon.at(u,blend(blend(held,release,entry),pan,exit));
    };
    paint(0.,  0xfffae4,0xfffeed,0xfff7d8);
    paint(.24, 0xfff5da,0xfffbe6,0xfef0cf);
    paint(.47, 0xffedc8,0xfff0ce,0xffefcb);
    paint(.71, 0xf9e3b9,0xf1d7ad,0xffeecb);
    paint(.89, 0xecd5ad,0xdbc49f,0xf9e6c1);
    paint(1.,  0xe1cda7,0xd6b991,0xedd9b4);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
    cairo_pattern_set_dither(moon.p,CAIRO_DITHER_BEST);
#endif
    cairo_set_source(c,moon.p);
    cairo_fill_preserve(c);

    // Edge colour lives inside the same surface. Two narrow pen widths
    // roll the rim into the broad light without covering an ink opening.
    playphraseme::Layer save(c);
    cairo_clip_preserve(c);
    cairo_set_source_rgba(c,.66,.51,.4,.105);
    cairo_set_line_width(c,2.5);
    cairo_stroke_preserve(c);
    cairo_set_source_rgba(c,.31,.31,.48,.14);
    cairo_set_line_width(c,.86);
    cairo_stroke(c);
}
} // namespace over_the_head
