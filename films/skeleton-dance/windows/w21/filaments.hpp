#pragma once
#include "motion.hpp"

namespace landing {
// At a few crossings the photographic pen survives better than the
// ivory. Recover the visible runs along their axes. Ends stop at a
// knuckle or behind a nearer contour. No part crosses a real release.
struct FinePen: Brush {
    const Passage& action;
    int owner;
    bool flat;
    FinePen(cairo_t* ctx,const Passage& move,int body,bool mono)
        :Brush(ctx),action(move),owner(move.actorIndex(body)),flat(mono){}
    void arc(Point a,Point u,Point v,Point z,double width) {
        a=action.map(a); u=action.map(u); v=action.map(v); z=action.map(z);
        m(a);b(u,v,z);
        cairo_set_line_width(c,width+2.24);
        color(flat?0x101010:0x0a0820);cairo_stroke_preserve(c);
        if(flat)stroke(width,0xe6e6e6);
        else{
            auto axis=normal(z-a);
            if(axis.y>0)axis=axis*(-1.);
            auto p=a-axis*(.5*width),q=a+axis*(.56*width);
            Gradient wash(p.x,p.y,q.x,q.y);
            wash.at(0,0xc7b79e);wash.at(.84,0xffefce);wash.at(1,0xfff5dc);
            lineWash(wash,width);
        }
    }
    void detail(){
        switch(action.key()){
        case 5134:
            if(owner==1){
                arc({284,272},{289,277},{295,282},{303,281},2.5);
                arc({322,275},{325,272},{325,268},{327,264},2.4);
            }
            break;
        case 5135:
            if(owner==1)arc({278,288},{281,292},{287,297},{298,296},2.6);
            break;
        case 5136:
            if(owner==1)arc({275,306},{286,307},{298,309},{309,303},2.1);
            break;
        case 5137:
            if(owner==1){
                arc({186,96},{192,96},{207,101},{215,105},1.65);
                arc({186,99},{191,101},{202,105},{211,108},1.55);
                arc({295,298},{304,299},{313,298},{322,290},1.65);
            }
            break;
        case 5145:
            if(owner==1)arc({276,227},{282,228},{287,227},{295,228},3.1);
            break;
        case 5171:
            if(owner==1)arc({289,270},{298,273},{311,281},{322,292},1.65);
            break;
        case 5311:
            if(owner==1){
                arc({294,263},{302,260},{310,258},{316,257},1.75);
                arc({294,266},{303,266},{312,269},{317,269},1.8);
            }
            break;
        case 5312:
            if(owner==0)arc({181,188},{190,196},{196,201},{203,210},4.3);
            if(owner==1)arc({172,263},{165,254},{163,247},{161,241},1.75);
            break;
        case 5313:
            if(owner==0)arc({167,177},{171,186},{175,197},{178,211},3.);
            if(owner==1){
                // The third digit lies against the ankle, half lost in
                // the bright ground between the shank and the wrist.
                arc({156,255},{161,248},{168,244},{176,242},2.);
                arc({157,257},{162,254},{172,248},{179,247},2.15);
                arc({161,258},{164,258},{171,256},{178,255},2.3);
                arc({161,252},{166,250},{171,248},{176,246},1.8);
            }
            break;
        case 5314:
            if(owner==0){
                arc({237.5,113},{237.5,125},{240,137},{246,147},1.85);
                arc({186,165},{186,169},{187,174},{187,181},2.4);
            }
            if(owner==1)arc({322,212},{324,222},{322,236},{319,247},3.3);
            break;
        case 5315:
            if(owner==0)arc({173,185},{169,199},{163,207},{158,215},3.2);
            break;
        case 5317:
            if(owner==1)arc({294,245},{299,247},{304,257},{312,263},2.);
            break;
        case 5320:
            // Both shafts run behind the hand. The foremost finger wraps
            // downwards and obscures their ends on the next drawing.
            if(owner==1){
                arc({171,311},{176,313},{181,314},{186,315},2.8);
                arc({171,316},{176,318},{180,318},{186,320},2.7);
            }else{
                arc({191,311},{192,315},{193,318},{196,323},2.3);
            }
            break;
        case 5322:
            if(owner==0){
                arc({258,218},{266,216},{275,216},{286,210},2.8);
                arc({265,213},{273,212},{281,210},{287,207},1.9);
            }
            break;
        case 5323:
            if(owner==1)arc({317,230},{318,235},{319,240},{320,246},1.9);
            break;
        case 5324:
            if(owner==1)arc({322,255},{322,263},{320,276},{317,284},2.2);
            break;
        case 5350:
            if(owner==1)arc({148,204},{157,194},{164,186},{177,181},2.9);
            else arc({198,166},{201,165},{204,163},{211,161},2.8);
            break;
        case 5351:
            // The toes point down behind the rising forearm. Through
            // the lower gap three light tips end at different heights.
            if(owner==0){
                arc({184,184},{185,191},{184,202},{183,207},2.65);
                arc({189,182},{191,191},{189,201},{187,205},2.35);
            }
            break;
        case 5352:
            if(owner==1){
                arc({222,318},{227,320},{232,321},{237,322},3.2);
                arc({222,325},{225,326},{229,326},{234,327},3.);
            }
            break;
        case 5353:
            if(owner==1)arc({179,178},{193,172},{204,169},{218,164},2.1);
            break;
        case 5356:
            if(owner==0){
                arc({352,250},{355,257},{357,262},{358,270},2.3);
                arc({255,276},{268,279},{276,293},{283,306},3.3);
                arc({207,311},{213,304},{227,290},{237,285},2.3);
                arc({204,307},{210,301},{219,294},{230,291},2.);
                arc({200,319},{210,314},{225,296},{235,287},2.);
            }
            if(owner==1){
                // The two hands project five distinct light ridges
                // together. The inner one is the faintest on release.
                arc({142,289},{151,286},{161,283},{166,284},3.4);
                arc({218,196},{229,194},{238,194},{247,193},1.45);
                arc({214,193},{225,190},{240,190},{251,190},1.5);
                arc({215,193},{227,189},{243,186},{252,184},1.65);
            }
            break;
        case 5358:
            if(owner==0){
                arc({208,252},{217,252},{224,252},{236,255},2.15);
                arc({338,213},{339,219},{341,227},{345,235},2.);
            }
            break;
        case 5359:
            if(owner==0){
                arc({234,225},{227,228},{218,233},{210,239},1.65);
                arc({234,230},{228,235},{218,241},{212,245},1.8);
            }
            break;
        case 5360:
            if(owner==0){
                arc({257,199},{252,199},{245,201},{236,203},1.7);
                arc({306,272},{313,276},{320,282},{329,283},4.1);
                arc({314,275},{314,276},{316,280},{315,285},2.7);
            }
            break;
        case 5361:
            if(owner==0)arc({390,173},{397,181},{405,192},{412,204},2.1);
            break;
        case 5363:
            if(owner==0)arc({417,211},{420,222},{424,235},{426,247},2.1);
            break;
        case 5362:
            if(owner==0)arc({408,194},{412,202},{417,212},{420,222},2.1);
            break;
        case 5364:
            if(owner==1){
                arc({117,326},{132,324},{159,323},{171,327},3.1);
                arc({101,331},{118,330},{151,332},{157,332},2.6);
            }
            break;
        case 5365:
            if(owner==0)arc({428,255},{427,261},{428,268},{428,274},1.85);
            if(owner==1){
                arc({113,328},{137,324},{159,324},{169,327},3.1);
                arc({101,331},{122,331},{141,333},{149,333},3.2);
            }
            break;
        case 5366:
            if(owner==1){
                arc({115,325},{145,324},{157,323},{168,326},2.7);
                arc({105,329},{119,329},{133,333},{147,332},2.6);
            }
            break;
        case 5371:
            if(owner==0){
                arc({391,285},{402,281},{410,279},{420,279},1.6);
                arc({395,286},{405,285},{422,284},{433,285},1.55);
                arc({391,295},{404,293},{420,295},{430,298},1.75);
                arc({393,300},{403,302},{416,306},{424,311},1.65);
                arc({390,301},{396,308},{405,314},{415,318},1.7);
            }else {
                arc({127,310},{133,302},{138,297},{146,288},1.95);
                arc({199,283},{211,288},{225,297},{233,302},2.4);
                arc({201,289},{212,293},{223,300},{232,303},1.7);
                arc({132,302},{138,295},{144,290},{149,286},1.45);
            }
            break;
        case 5383:
            if(owner==1){
                // The little finger and thumb curve inwards. Both tips
                // nearly disappear in the shadow on the ground.
                arc({249,213},{246,216},{244,222},{243,229},2.15);
                arc({265,215},{272,221},{274,231},{275,241},2.);
            }
            break;
        case 5387:
            if(owner==1){
                arc({259,270},{268,272},{277,281},{283,290},1.8);
                arc({261,272},{264,277},{277,285},{282,291},1.7);
                arc({260,275},{264,279},{271,286},{278,292},1.7);
            }
            break;
        case 5373:
            if(owner==1)arc({228,152},{230,157},{232,164},{238,171},3.3);
            break;
        }
    }
};
} // namespace landing
