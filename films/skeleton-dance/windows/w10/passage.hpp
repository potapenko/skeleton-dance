#pragma once
#include "bone.hpp"

namespace flight {

// Looking back through the cage, different depths pass the lens at
// different speeds. The stone and sky behind the pelvis never scale.
struct Passage : Bones {
    const double t;
    explicit Passage(cairo_t *ctx,const Style& s,double time):Bones(ctx,s),t(time-2530.){}
    struct Pelvis {
        double centre,left,right,high,lowL,lowR,notchX,notchY,gap,waist;
    };
    Pelvis support() const {
        static constexpr Pelvis poses[]={
            {239,205,273,144,209,210,237,204,5,177}, // 2536
            {239,206,272,144,207,205,237,189,7,176},
            {240,210,267,150,195,195,239,178,6,177},
            {240,207,272,146,192,193,241,164,7.6,170},
            {241,201,284,144,197,199,238,171,8,178},
            {241,190,293,138,201,202,237,170,13,177},
            {240,179,300,130,207,208,236,167,15,177},
            {238,170,309,123,211,213,235,163,18.5,177},
            {239,157,320,110,223,226,235,155,25,180},
            {239,135,344,88,237,240,235,143,33,183},
            {239,106,378,60,263,265,238,132,50,181},
            {242,57,422,19,273,277,237,104,72,171},
            {241,-4,479,-37,291,300,240,76,100,160},
            {235,-51,511,-108,312,330,241,36,141,152},
            {239,-121,599,-184,343,380,250,-12,182,140},
            {248,-184,690,-273,363,416,259,-89,245,108},
            {254,-315,865,-472,390,465,268,-239,347,60},
            {260,-468,994,-598,433,543,272,-312,463,30}
        };
        int i=std::clamp(int(t)-6,0,16);
        auto a=poses[i],b=poses[i+1];
        double u=unit(t-i-6);
        auto v=[&](double Pelvis::*field){return lerp(a.*field,b.*field,u);};
        return {v(&Pelvis::centre),v(&Pelvis::left),v(&Pelvis::right),v(&Pelvis::high),
                v(&Pelvis::lowL),v(&Pelvis::lowR),v(&Pelvis::notchX),v(&Pelvis::notchY),
                v(&Pelvis::gap),v(&Pelvis::waist)};
    }
    void pelvis(Pelvis p){
        const double a=p.left,b=p.right,x=p.centre,w=p.waist;
        const double L=x-a,R=b-x,l=p.lowL,r=p.lowR;
        const double nx=p.notchX,ny=p.notchY,d=p.gap;
        const double ratio=range(t,14.,19.);
        const double h=p.high,k=lerp(2.,8.,ratio);
        const double h1=h+(w-h)*.34;
        const double h2=h+(w-h)*.25;
        const double wl=a+(.25+.09*ratio)*L,wr=b-(.24+.035*ratio)*R;
        const double nl=nx-d, nr=nx+d;
        const double vl=ny+(.41-.06*ratio)*(l-ny);
        const double vr=ny+(.39-.06*ratio+.084*window(t,16.,18.,18.,19.))*(r-ny);
        // Inner and outer extremes on the lower lobes. These stations
        // move out of view before the toes do.
        Point left=motion(t,{{6,206,230},{8,211,233},{9,207,231},{10,204,232},{11,198,231},
            {12,193,229},{13,186,229},{14,173,224},{15,155,218},{16,127,208},
            {17,94,186},{18,41,158},{19,-15,125},{20,-76,92},{21,-160,38},{22,-261,-28},{23,-353,-102}});
        Point right=motion(t,{{6,244,270},{8,246,267},{9,244,265},{10,242,273},{11,243,277},
            {12,244,277},{13,244,286},{14,247,295},{15,259,322},{16,267,360},
            {17,290,392},{18,304,438},{19,338,489},{20,378,549},{21,455,656},{22,541,758},{23,629,874}});
        double ol=left.x,il=left.y,ir=right.x,orr=right.y;
        double cl=lerp(ol,il,.46),cr=lerp(ir,orr,.53);
        double yl=w+.61*(l-w),yr=w+.56*(r-w);
        move(x,h+(w-h)*.19);
        curve(x-.39*L,h+.12*(w-h),a+.32*L,h-.07*(w-h),a+.15*L,h+k);
        curve(a-.03*L,h+.1*(w-h),a-.07*L,h1,a+.092*L,h1+.23*(w-h));
        curve(a+.19*L,h1+.4*(w-h),wl,w-.25*(w-h),wl,w);
        curve(wl,w+.21*(l-w),ol,w+.31*(l-w),ol,yl);
        curve(ol,yl+.64*(l-yl),cl-.31*(il-ol),l,cl,l);
        curve(cl+.32*(il-ol),l,il,l-.12*(l-w),il,l-.36*(l-w));
        curve(il,lerp(vl,l,.27),nl,vl+.25*(l-vl),nl,vl);
        curve(nl,lerp(ny,vl,.31),nx-.52*d,ny,nx,ny);
        curve(nx+.59*d,ny,nr,lerp(ny,vr,.28),nr,vr);
        curve(nr,vr+.18*(r-vr),ir,lerp(vr,r,.24),ir,r-.36*(r-w));
        curve(ir,r-.13*(r-w),cr-.33*(orr-ir),r,cr,r);
        curve(cr+.31*(orr-ir),r,orr,yr+.58*(r-yr),orr,yr);
        curve(orr,w+.32*(r-w),wr,w+.23*(r-w),wr,w);
        curve(wr,w-.28*(w-h),b-.075*R,h2+.42*(w-h),b-.019*R,h2+.16*(w-h));
        curve(b+.05*R,h2-.13*(w-h),b-.095*R,h-.02*(w-h),b-.27*R,h+.015*(w-h));
        curve(b-.5*R,h,x+.23*R,h+(w-h)*.25,x,h+(w-h)*.19);
        close();plane({x,h+.50*(r-h)},1.27*L,0.,1.37);
    }
    void vertebra(double x,double y,double r,double h,bool tips){
        // Each vertebra overlaps the one below. A pair of processes
        // projects from each of the lower three, with unequal slopes.
        double shadow=std::max(1.,h*.245);
        auto form=[&](double d){
            move(x-.85*r,y-h+d);
            if(tips) {
                curve(x-r*.90,y-h*.89+d,x-r*.79,y-h*.84+d,x-r*.82,y-h*.65+d);
                curve(x-r*1.16,y-h*.69+d,x-r*1.59,y-h*1.23+d,x-r*1.64,y-h*.74+d);
                curve(x-r*1.67,y-h*.45+d,x-r*1.09,y-h*.27+d,x-r*.81,y-h*.28+d);
            }else{
                curve(x-r*.96,y-h*.54+d,x-r*1.12,y-h*.45+d,x-r*.81,y-h*.28+d);
            }
            curve(x-r*.48,y+.12*h+d,x+r*.54,y+.08*h+d,x+.82*r,y-.28*h+d);
            if(tips){
                curve(x+r*1.03,y-h*.26+d,x+r*1.73,y-h*.66+d,x+r*1.6,y-h*.92+d);
                curve(x+r*1.47,y-1.21*h+d,x+r*1.16,y-h*.68+d,x+r*.82,y-h*.67+d);
                curve(x+r*.89,y-h*.78+d,x+r*.86,y-h*.89+d,x+r*.89,y-h+d);
            }else{
                curve(x+r*1.07,y-h*.46+d,x+r*.95,y-h*.75+d,x+r*.89,y-h+d);
            }
            curve(x+r*.45,y-h*1.32+d,x-r*.4,y-h*1.24+d,x-.85*r,y-h+d);close();
        };
        form(shadow);fillEdge(light.flat?0x4a4358:0x51455f,1.28,pen);
        form(0);plane({x,y-h*.48},r*1.13,0.,1.04);
    }
    void spine(Pelvis p){
        if(t<7.4||t>19.)return;
        // From the sacrum upward. The intervals expand faster at the
        // upper end. Preserve the three short projected side hooks.
        struct Axis{double x,base,r;std::array<double,8> step;};
        static const Axis keys[]={
            {240,173,8,{7,6,6,8,8,9,10,11}},
            {241,168,9,{7,7,7,8,8,9,11,13}},
            {237,159,11,{7,8,8,9,10,11,13,15}},
            {238,156,13,{9,11,11,12,13,15,16,19}},
            {237,152,16,{8,10,11,13,15,19,23,30}},
            {238,143,18,{11,14,16,16,22,25,34,42}},
            {239,139,19,{14,14,16,20,22,28,29,44}},
            {241,126,25,{19,21,21,23,26,35,39,50}},
            {242,104,32,{20,22,22,32,35,45,55,60}},
            {242,78,45,{39,42,43,54,63,72,78,91}},
            {241,36,55,{44,50,57,68,85,95,104,120}},
            {242,15,65,{69,72,82,99,112,126,136,145}},
            {242,-48,76,{88,98,107,116,135,145,168,175}}
        };
        const int k=std::clamp(int(t)-7,0,11);
        auto a=keys[k],b=keys[k+1];
        double u=unit(t-7-k);
        double x=lerp(a.x,b.x,u),y=lerp(a.base,b.base,u);
        double radius=lerp(a.r,b.r,u);
        for(int i=0;i<8&&y>-45.;++i){
            double h=lerp(a.step[i],b.step[i],u);
            double width=radius*std::array<double,8>{.78,.96,1.12,1.21,1.51,1.84,2.23,2.6}[i];
            double sway=(p.notchX-p.centre)*.26+i*.21;
            vertebra(x+sway,y,width,h*1.18,i<3);y-=h;
        }
    }
    void leg(bool r){
        if(t<7.7||t>=23)return;
        Point hip=r?motion(t,{{8,259,186},{10,271,183},{13,276,188},{14,296,201},
                        {15,326,214},{16,348,197},{17,370,181},{18,405,185},
                        {19,449,189},{20,552,180},{22,705,187}})
                   :motion(t,{{8,216,186},{10,209,183},{13,195,185},{14,179,190},
                        {15,159,195},{16,132,202},{17,108,184},{18,76,184},
                        {19,31,187},{20,-67,187},{22,-235,214}});
        Point knee=r?motion(t,{{8,272,193},{9,286,199},{10,292,200},{11,304,203},
                      {12,307,206},{13,318,208},{14,358,240},{15,372,266},
                      {16,392,303},{17,450,331},{18,505,363},{19,578,392},
                      {20,632,411},{22,747,450}})
                    :motion(t,{{8,205,193},{9,190,199},{10,186,203},{11,181,205},
                      {12,173,205},{13,161,209},{14,132,231},{15,123,259},
                      {16,84,293},{17,44,330},{18,-16,357},{19,-108,385},
                      {20,-139,413},{22,-284,444}});
        Point heel=r?motion(t,{{8,257,189},{9,265,193},{10,269,196},{11,268,201},
                      {12,275,202},{13,279,206},{14,282,221},{15,270,231},
                      {16,271,231},{17,268,237},{18,297,233},{19,334,220},
                      {20,392,194},{21,438,207},{22,497,223},{23,600,231}})
                    :motion(t,{{8,216,190},{9,214,194},{10,214,194},{11,208,200},
                      {12,204,201},{13,198,204},{14,186,219},{15,184,231},
                      {16,210,229},{17,183,225},{18,159,221},{19,122,200},
                      {20,87,182},{21,31,190},{22,-29,232},{23,-136,252}});
        Point ball=r?motion(t,{{8,257,191},{9,267,195},{10,270,199},{12,276,204},{13,281,206},
                      {14,282,225},{15,269,235},{16,268,256},{17,264,272},{18,286,290},
                      {19,315,264},{20,356,262},{21,405,272},{22,472,295},{23,572,317}})
                    :motion(t,{{8,214,191},{9,212,195},{10,213,195},{11,205,201},{13,194,207},
                      {14,182,224},{15,179,233},{16,202,246},{17,185,269},{18,162,274},
                      {19,132,282},{20,107,244},{21,52,251},{22,-11,290},{23,-129,307}});
        Point end=r?motion(t,{{8,260,194},{9,270,203},{10,271,205},{11,270,213},{12,276,218},
                       {13,284,222},{14,279,248},{15,268,288},{16,258,322},{17,251,347},
                       {18,261,373},{19,261,404},{20,285,410},{21,328,411},{22,410,392},{23,552,400}})
                   :motion(t,{{8,210,194},{9,205,207},{10,205,208},{11,197,215},{12,190,217},
                       {13,184,218},{14,170,241},{15,174,290},{16,199,307},{17,189,343},
                       {18,172,346},{19,178,405},{20,178,415},{21,111,395},{22,28,384},{23,-68,411}});
        double w=track(t,{{8,5},{9,7},{10,8},{11,9},{12,10},{13,11},{14,14},
                          {15,18},{16,23},{17,25},{18,26.1},{20,52},{22,69}});
        double dir=r?1.:-1.;
        shaft(knee,heel,w*.77,dir*4.,.37);
        shaft(hip,knee,w,dir*-3.2,.06);
        if(t<19.5) {
            // Hide the hip end behind its socket before it crosses
            // the border, including the narrow sliver on 2549.
            oval(hip.x,hip.y,w*.6,w*.62,dir*23);plane(hip,w,.09);
        }
        joint(knee,w*.7,r?14.:41.);
        double radius=track(t,{{8,2.7},{10,5.7},{11,6.3},{12,7.6},{13,8.2},
                        {14,9.7},{15,13.},{16,15.8},{17,18.7},{18,20.7},
                        {19,23.7},{20,30},{21,33},{22,38},{23,45}});
        double toeWidth=radius*(.273+.06*range(t,18.,21.));
        // The last tip on the right clears its neighbour later than
        // the left. Keep the little split in projection on 2547–48.
        double split=r?range(t,16.,17.):range(t,15.,16.);
        for(int j=3;j>=0;--j){
            double factor=j==3?split:1.;
            if(factor<.01)continue;
            double run=(j-1.-.5*split)*toeWidth*1.77;
            if(j==3)run-=toeWidth*1.77*(1.-factor);
            Point a=ball+Point{run,-.3*radius};
            Point p=end+Point{run*(r?.95:.88),toeWidth*std::array<double,4>{-.95,.08,.61,-1.42}[j]};
            Point u=mix(a,p,.32)+Point{dir*.15*radius,0};
            Point v=mix(a,p,.8)+Point{dir*.12*radius,0};
            band(a,u,v,p,toeWidth*factor*1.28,toeWidth*1.13*factor,
                 toeWidth*1.29*factor,toeWidth*.71*factor);
            plane(mix(heel,end,.45),std::hypot(end.x-heel.x,end.y-heel.y),.03,1.05);
            oval(p.x,p.y,toeWidth*.66*factor,toeWidth*1.08*factor);fill(light.flat?ivory:0xe7dac1);
        }
        Point axis=ball-heel;
        double span=std::max(radius*.9,std::hypot(axis.x,axis.y));
        Layer jointSpace(c);
        shift(ball.x,ball.y);rotate(std::atan2(-axis.x,axis.y)/rad);
        // The overlapping ankle bones share a surface. Interrupt the
        // two crease strokes at opposite sides, as in the drawing.
        double h=radius*(1.+.14*range(t,18.,21.));
        move(-h,-.14*h);
        curve(-h*1.04,-span*.41,-h*.78,-span*.6,-h*.82,-span);
        curve(-h*.88,-span-h*1.08,h*.63,-span-h*1.01,.84*h,-span);
        curve(h*.88,-span*.69,h*1.1,-.62*h,h,-.2*h);
        curve(1.06*h,.39*h,h*.6,.66*h,.23*h,.41*h);
        curve(-.18*h,.33*h,-.27*h,.42*h,-.5*h,.38*h);
        curve(-.83*h,.44*h,-h,.14*h,-h,-.14*h);close();
        plane({0,-span*.5},span+h*.8,.03,1.19);
        move(-.82*h,-span*.65);
        curve(-.69*h,-span*.96,h*.44,-.89*span,h*.69,-span*.54);
        stroke(1.19,pen);
        move(.97*h,-.18*span);
        curve(.64*h,-.45*span,-.26*h,-.44*span,-.89*h,-.24*span);
        stroke(1.16,pen);
    }

    struct Cage {
        double upper,lower,centre;
        // Inner and outer extent of each visible strip. Zero width
        // means that rib is still behind its neighbour.
        std::array<double,12> left,right;
    };
    Cage frame() const {
        static constexpr Cage keys[]={
           {154,207,182,{206,206,210,210,214,214,216,216,218,218,220,220},
                         {270,270,266,266,264,264,260,260,257,257,255,255}},
           {119,236,179,{175,182,183,183,184,184,185,185,186,186,187,187},
                         {304,296,295,295,294,294,293,293,292,292,291,291}},
           {72,285,177,{121,140,142,149,151,157,159,168,169,169,170,170},
                        {357,343,341,327,325,315,313,307,306,306,305,305}},
           {15,342,181,{60,77,79,95,97,111,112,128,130,137,139,148},
                        {432,418,416,396,394,374,372,358,356,339,337,325}},
           {-47,392,177,{-28,-8,7,36,52,58,65,84,94,99,103,118},
                          {510,491,475,443,435,422,413,389,380,372,365,352}},
           {-85,421,175,{-68,-42,-25,4,14,28,34,63,72,77,81,99},
                          {549,524,508,480,462,449,435,413,401,395,383,367}},
           {-165,495,175,{-127,-94,-75,-49,-39,-23,2,19,28,61,74,79},
                          {602,574,544,531,506,492,475,460,446,418,402,397}},
           {-228,576,176,{-189,-148,-122,-96,-81,-65,-41,-26,-11,18,28,38},
                          {680,657,610,593,561,543,525,509,508,474,461,444}},
           {-330,648,157,{-286,-252,-201,-174,-140,-123,-97,-71,-58,-43,-34,-19},
                          {749,725,697,670,626,609,586,563,548,522,518,501}},
           {-426,775,153,{-344,-304,-274,-225,-192,-177,-160,-134,-123,-105,-85,-68},
                          {829,799,767,731,694,665,633,613,602,567,555,536}}
        };
        int k=std::clamp(int(t)-8,0,8);
        double u=unit(t-8-k);
        auto a=keys[k],b=keys[k+1];
        for(int i=0;i<12;++i){
            a.left[i]=lerp(a.left[i],b.left[i],u);
            a.right[i]=lerp(a.right[i],b.right[i],u);
        }
        a.upper=lerp(a.upper,b.upper,u);
        a.lower=lerp(a.lower,b.lower,u);
        a.centre=lerp(a.centre,b.centre,u);
        return a;
    }
    void arch(const Cage& cage,int index,bool r){
        const auto &pair=r?cage.right:cage.left;
        double outside=pair[index*2],inside=pair[index*2+1];
        double width=std::abs(inside-outside);
        if(width<.12)return;
        double x=239.,mid=cage.centre;
        double distance=std::abs(outside-x);
        double depth=std::abs(outside-pair[0]);
        const double z=cage.upper+depth*.84;
        double base=cage.lower-depth*.69;
        if(index>0)base-=range(t,10.,12.)*index*1.55;
        double rear=std::max(.5,width*.88);
        // Some arcs face the light right up to the vertebra. The
        // intervening side planes catch it only as they roll forward.
        double lightY=lerp(z,mid,r?.62:.56);
        double crest=track(t,{{8,0},{9,-1.0},{10,42.-index*4.5},{11,64.-index*6.},
                    {12,82.-index*5.},{13,89.-index*5.5},{14,105.-index*6.},{16,163.}});
        crest=std::min(crest,distance*.53);
        Layer side(c);shift(x,0);scale(r?1:-1,1);
        const double w=distance-width;
        const double v=mid-z, h=base-mid;
        const double inner=std::max(0.,crest-.39*width);
        move(0,z);
        curve(distance*.71,z-.02*v,distance,z+.48*v,distance,mid);
        curve(distance,mid+.63*h,.72*distance,base-.06*h,crest,base);
        curve(inner,base,inner,base-width*.67,crest,base-width);
        curve(.62*w,base-width-.1*h,w,mid+.57*h,w,mid);
        curve(w,z+v*.54,w*.72,z+rear,0,z+rear);
        close();
        if(light.flat)fillEdge(ivory,1.28,pen);
        else {
            Gradient bone(0,z,0,base);
            double q=unit((lightY-z)/(base-z));
            // In the middle of the push, the outermost strip leaves
            // sight before the inner arc. Do not extinguish every
            // stripe on the same half-exposure.
            double advance=std::array<double,6>{.6,.72,.58,.37,.26,.13}[index];
            double visible=track(t,{{9,0},{10,1},{11,1},{11.5,advance},
                                  {12,0},{13,0},{13.5,1.-advance},{14,1},{15,1},{16,1}});
            double front=(index%2?1.-visible:visible);
            double roll=window(t,9.,10.,11.,12.);
            // The outer plane of the first two openings turns into
            // light earlier on the left of the spine.
            if(index==0&&!r)front=std::max(front,roll);
            bone.at(0,blend(0x7a6874,0xffedd4,front));
            bone.at(q-.04,blend(0x645570,0xfff0cc,front));
            bone.at(q+.045,r?0xfff7da:0xf1dab5);
            bone.at(.68,0xfff2c9);bone.at(.98,0xe1cbb6);
            fillEdge(bone,1.24,pen);
        }
    }
    void through(){
        if(t<6){paint(pen);return;}
        if(t>=23.)return;
        Cage plane=frame();
        if(t<17.){
            double rx=track(t,{{6,6.3},{7,15.3},{8,32.5},{9,64.},{10,118.},
                                {11,186.},{12,270.},{13,322.},{14,367.},{15,422.},{16,501.},{17,600.}});
            double ry=track(t,{{6,5.85},{7,13.15},{8,27.2},{9,58.},{10,106.},
                                {11,164.},{12,221.},{13,253.},{14,342.},{15,423.},{16,495.},{17,602.}});
            Point centre=motion(t,{{6,236,184},{7,235.4,183},{8,238,182},{9,239,178},
                               {10,239,179},{11,245,179},{12,240,178},{14,239,173},{17,239,168}});
            // The aperture masks the painted set. No set colour enters
            // the throat outside it. The rim and the ribs pass in front.
            Layer clip(c);
            cairo_rectangle(c,-1,-1,490,362);
            oval(centre.x,centre.y,rx,ry);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);fill(pen);
            cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
            oval(centre.x,centre.y,rx,ry);this->clip();
            details(plane);
        } else details(plane);
    }
    void details(const Cage& cage){
        leg(false);leg(true);
        auto hips=support();
        pelvis(hips);
        if(t>=8.&&t<17.) {
            // The arcs have thickness. A recessed side wall is visible
            // between them, not another view of the lawn.
            if(t>=9.&&t<17.){
                Layer wall(c);
                double inset=track(t,{{8.8,32},{9,57},{10,70},{11,93},{12,105},
                   {13,127},{14,165},{15,211},{16,281},{17,392}});
                double top=track(t,{{9,118},{10,116},{11,103},{12,99},
                   {13,89},{14,47},{15,-4},{16,-77},{17,-230}});
                double bottom=track(t,{{9,231},{10,257},{11,280},{12,314},
                   {13,333},{14,362},{15,415},{16,461},{17,596}});
                cairo_rectangle(c,-1,-1,490,362);
                double upperMid=cage.centre;
                move(236.,top);
                curve(236-inset*.59,top,236-inset,top+.39*(upperMid-top),236-inset,upperMid);
                curve(236-inset,upperMid+.49*(bottom-upperMid),236-inset*.43,bottom,236.,bottom);
                curve(236+inset*.50,bottom,236+inset,upperMid+.43*(bottom-upperMid),236+inset,upperMid);
                curve(236+inset,top+.39*(upperMid-top),236+inset*.55,top,236,top);close();
                cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
                Gradient shade(140,18,201,318);
                shade.at(0,0x554369);shade.at(.7,0x635370);shade.at(1,0x443858);
                fill(shade);
            }
            double w=track(t,{{8,0},{9,7},{10,49},{11,68},{12,86},{13,99},{14,109},{15,129},{17,189}});
            double high=track(t,{{8,205},{9,231},{10,249},{11,271},{12,298},{13,315},{14,341},{15,392},{17,521}});
            if(w>0.){
                move(239-w,high+12);
                curve(238.-w*.74,high-6,236.+w*.5,high+3,239+w,high+5);
                line(239+w,cage.lower);line(239-w,cage.lower);close();
                plane({238.,high+22},w+5);
            }
            for(int j=0;j<6;++j){arch(cage,j,false);arch(cage,j,true);}
        }
        spine(hips);
    }
};
} // namespace flight
