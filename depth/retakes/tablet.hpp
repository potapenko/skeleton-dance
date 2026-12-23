#pragma once
// The oblique tablet catches light on its sloping side and its narrow
// top. The dark recessed front and the supporting foot see no such light.
// Draw onto the scenery before any body or exposure change crosses it.
namespace procession {
struct ReflectingTablet : Stage {
    void paint(cairo_t* c,const Cue& cue)const{
        Stage::paint(c,cue);
        auto at=camera(cue);
        double left=at.x-1973.*std::floor(at.x/1973.);
        // The shoulder of the tall stone catches the same cold incident
        // light. The forehead passes in front of it during the approach.
        // Preserve the hand-painted bright streak on the outside plane.
        {
            Layer side(c);
            Brush obelisk(c);
            double paper=left>328.?left-1973.:left;
            if(paper+488.>=295.){
                obelisk.shift(-paper,at.y);
                obelisk.poly({{295,72},{306,74},{311,81},{319,142},{327,154},
                              {319,159},{307,149},{303,86},{301,77}});
                obelisk.fill(0xffecd9,.23);
            }
        }
        // A small patch of air above the hollow separates the approaching
        // dark trunk from the open sky. Keep it on the same unwrapped roll.
        {
            Brush air(c);
            double gap=1936.-left;
            if(gap>985.)gap-=1973.;
            if(gap>-136. && gap<624.)
                air.halo({gap,94.+at.y},134.,61.,0xa7aacf,.095);
        }
        if(left>957. || left+488.<878.)return;
        Layer keep(c);
        Brush edge(c);
        edge.shift(-left,at.y);
        edge.poly({{880,101},{894,95},{935,95},{955,139},{944,145},{924,102}});
        edge.clip();
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        cairo_rectangle(c,878.,92.,80.,57.);
        edge.poly({{880,101},{923,101},{945,145},{900,146}});
        edge.clip();
        edge.paint(0xfff2ee,.36);
    }
};
} // namespace procession
