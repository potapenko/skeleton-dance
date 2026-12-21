#pragma once
#include "clock.hpp"
#include "../../../../engine/scene.hpp"

namespace owl {
struct Direction {
    bool flat=false,glints=true,bird=true,eyes=true,perch=true,dynamics=true;
    Color moon=0xffefa9,iris=0xffcf73;
};

struct Glance {
    // The camera follows the bridge of the beak. Hand-read eye boxes are
    // independent: the far socket narrows before the nearer pupil turns.
    struct Pair { double first,left,top,width,height,x,y,w,h; };
    static constexpr Pair eyes[]={
        {449,3,24,240,299,249,25,239,296},{511,3,24,240,299,249,25,239,296},
        {512,29,34,214,273,244,36,226,275},{514,56,48,189,248,246,48,204,253},
        {516,80,62,164,221,243,63,178,224},{518,103,78,142,186,244,79,149,189},
        {520,116,88,131,166,244,88,138,172},{522,133,97,118,153,248,98,123,160},
        {524,139,104,106,136,244,107,107,141},{526,144,113,101,127,244,114,97,129},
        {528,153,115,92,117,245,120,89,117},{530,161,124,84,103,243,126,87,106},
        {532,167,128,77,93,244,130,76,95},{534,176,132,69,89,244,133,71,90},
        {536,182,135,61,82,244,140,65,79},{538,189,140,56,75,245,143,57,71},
        {540,194,148,50,64,244,149,50,63},{542,200,149,42,59,243,152,45,56},
        {544,204,152,40,55,244,155,42,50},{546,206,154,37,51,244,158,38,46},
        {548,209,156,35,45,245,160,33,42},{550,215,161,29,39,244,162,31,40},
        {552,214,163,29,38,242,163,27,38},{554,219,164,25,34,244,165,24,34},
        {556,221,166,23,31,244,167,22,30},{558,226,167,21,29,247,167,19,29},
        {561,227,168,20,29,248,167,19,29},{575,227,168,20,29,248,167,19,29},
        {577,228,162,20,29,250,165,17,25},{579,230,158,21,28,251,160,18,26},
        {581,232,153,21,28,252,156,17,23},{583,234,148,19,27,255,150,14,23},
        {585,233,142,21,28,254,145,14,23},{587,233,138,23,27,257,143,13,20},
        {589,234,133,22,28,258,138,12,19},{591,236,129,22,26,260,132,11,18},
        {593,237,129,22,26,260,132,11,19},{595,236,130,23,26,260,133,11,18},
        {597,236,130,23,26,260,133,11,18},{599,237,133,22,27,260,135,11,18},
        {601,241,139,21,25,262,142,11,19},{603,245,148,22,25,265,151,11,19},
        {605,248,162,21,22,268,165,10,17},{607,248,165,22,24,268,167,10,15},
        {637,248,165,22,24,268,167,10,15},{641,243,165,21,26,265,167,12,17}
    };
    double f,open,turn,ruff,exhale;
    Pair box{};
    double value(double Pair::*field)const{
        auto a=eyes,end=eyes+std::size(eyes);
        while(a+1<end&&a[1].first<=f)++a;
        if(a+1==end||f<=a->first)return a->*field;
        auto key=[&](int i){return Key{a[i].first,a[i].*field};};
        double span=a[1].first-a->first,u=(f-a->first)/span;
        double l=a==eyes?0:tangent(key(-1),key(0),key(1));
        double r=a+2==end?0:tangent(key(0),key(1),key(2));
        return lerp(a[0].*field,a[1].*field,ease(u))+span*u*(1-u)*(l*(1-u)-r*u);
    }
    static double aperture(double t) {
        return track(t,{{449,0},{450,1},{451,2},{452,3},{453,4},{454,5},
             {455,6},{456,7},{457,8},{473,8},{474,7},{475,6},{476,5},{477,4},
             {478,3},{479,2},{480,1},{481,0},{483,0},{484,1},{485,2},{486,4},
             {487,6},{488,7},{489,8},{491,8},{492,7},{493,6},{494,4},{495,2},
             {496,1},{497,0},{499,0},{500,1},{501,2},{502,4},{503,6},{504,7},{505,8}});
    }
    explicit Glance(double time):f(time),open(aperture(time)),turn(range(f,575,593)),
        ruff(track(f,{{575,0},{579,.21},{585,.60},{591,1},{597,1},{601,.64},{605,.05},{607,0}})),
        exhale(f<=607.?0.:window(f,607.,609.,636.,640.)*(.5-.5*std::cos((f-607)*pi*.5))) {
        if(f>=606.&&f<639.){
            double beat=std::fmod(f-606.,4.);
            exhale=window(beat,1.,2.,3.,4.);
        }
        box={f,value(&Pair::left),value(&Pair::top)-5.5*exhale,value(&Pair::width)-1.5*exhale,
             value(&Pair::height),value(&Pair::x)+exhale,value(&Pair::y)-5.3*exhale,
             value(&Pair::w),value(&Pair::h)+1.5*exhale};
    }
};

// A lid is a pair of linked curves. The folds, aperture, pupil and white
// wedge have different jobs. Clipping them to one aperture prevents a
// glint escaping during the close, including the two bright exposures.
struct Eye: Brush {
    const Glance& g;
    const Direction& style;
    static constexpr Color night=0x0c091d;
    Eye(cairo_t* c,const Glance& gaze,const Direction& d):Brush(c),g(gaze),style(d){}
    struct Fold {double top,bottom,edge,angle,flat;};
    static constexpr Fold fold[]={
        {168,169,.42,.02,0},{158,182,2.6,.08,0},{146.7,199,4.,.13,0},
        {130,215,6.6,.26,0},{111,230,8.6,.33,0},{85,257,12.4,.45,0},
        {60,280,16.,.61,0},{42,303,21.,.82,.5},{24,324,26.,1.,1.}
    };
    double h(double Fold::*v)const{
        int i=std::min(7,int(g.open));
        return lerp(fold[i].*v,fold[i+1].*v,g.open-i);
    }
    // Coordinates of the temporal and nasal corners, crown, brow
    // break and lower arc. The left and right lids are different drawings.
    // Their extrema migrate as the head becomes visible in the pullback.
    void lid(double extra,bool other) {
        const double upper=h(&Fold::top)-extra,lower=h(&Fold::bottom)+extra;
        const double a=range(g.open,1.,7.);
        const double full=range(g.open,6.,8.);
        const double reveal=range(g.f,509.,522.);
        const double u=lerp(170.,172.,a);
        const double opening=u-upper,fall=lower-u;
        using Path=std::array<Point,12>;
        Path near={{{0,173},{14,102},{58,48},{121,24},{143,36},{190,64},
                    {224,84},{239,153},{221,249},{181,304},{109,323},{38,289}}};
        Path far={{{0,160},{16,86},{56,42},{109,24},{134,40},{191,66},
                   {219,77},{239,163},{225,253},{180,310},{109,322},{39,292}}};
        Path retreat={{{0,178},{14,109},{60,45},{98,24},{126,38},{185,79},
                       {222,98},{239,154},{216,256},{176,311},{112,319},{37,285}}};
        Path narrow={{{0,u},{14,u-.45*opening},{60,u-.88*opening},{110,upper},
              {132,upper+.02*opening},{187,u-.74*opening},{222,u-.45*opening},
              {240,u-.037*opening},{224,u+.42*fall},{179,u+.845*fall},
              {112,lower},{41,u+.73*fall}}};
        Path wide={{{0,u},{14,u-.63*opening},{60,u-.90*opening},{114,upper},
                 {141,upper+.022*opening},{185,u-.88*opening},{222,u-.59*opening},
                 {240,u-.042*opening},{224,u+.56*fall},{179,u+.9*fall},
                 {112,lower},{39,u+.824*fall}}};
        Path contour{};
        for(size_t j=0;j<contour.size();++j) {
            auto q=mix(other?far[j]:near[j],retreat[j],reveal*(other?.63:1.));
            if(j>=1&&j<=6)q.y-=extra;
            if(j>=8)q.y+=extra;
            Point pt=mix(mix(narrow[j],wide[j],a),q,full);
            // The iris is squeezed most at the lateral corners while the
            // lid is part-open. The brow reaches its break one pose later.
            const double corner=std::abs(pt.x-120.)/120.;
            const double close=track(g.open,{{0,0},{3,0},{4,.04},{5,.104},{6,.163},{7,.122},{8,0}});
            double edge=range(corner,.12,.95);
            pt.y=u+(pt.y-u)*(1.-close*edge);
            pt.y+=track(g.open,{{0,0},{1,2.},{2,.8},{4,0},{6,1.},{7,2.8},{8,0}});
            if(g.open>6.)pt.y+=(pt.y<170?5.7:-5.2)*window(g.open,6.,6.98,7.06,8.);
            if(j==0||j==11)pt.y+=1.8*full;
            if(j==8)pt.y+=3.1*full;
            contour[j]=pt;
        }
        auto at=[&](int i){return contour[(i+12)%12];};
        auto slope=[&](int i){
            Point tangent=(at(i+1)-at(i-1))*(1./6.);
            if(i==0||i==7)return Point{0,tangent.y*lerp(.24,1.,a)};
            if(i==3)return Point{lerp(tangent.x,tangent.x*.49,full),0};
            return tangent;
        };
        m(at(0));
        for(int i=0;i<12;++i){
            int next=(i+1)%12;
            b(at(i)+slope(i),at(next)-slope(next),at(next));
        }
        close();
    }
    // The current path is the actual aperture, including the reflected
    // far lid. Work in its local coordinates so the penumbra shrinks with
    // the eye. Compute one opacity before converting to an 8-bit mask.
    void shadeIris() {
        constexpr int samples=2;
        constexpr float radius=18.f*samples;
        double x0,y0,x1,y1;
        cairo_path_extents(c,&x0,&y0,&x1,&y1);
        x0=std::floor(x0)-1.;y0=std::floor(y0)-1.;
        const int w=int(std::ceil(x1+1.-x0))*samples;
        const int hgt=int(std::ceil(y1+1.-y0))*samples;
        std::vector<float> distance(w*hgt,radius*radius);
        // Only the narrow strip around a segment can receive its light.
        // Use the nearest segment once, even where the corners meet.
        auto segment=[&](Point a,Point b){
            float ax=a.x,ay=a.y,dx=b.x-ax,dy=b.y-ay;
            float length2=dx*dx+dy*dy;
            if(length2<1.e-8f)return;
            int left=std::max(0,int(std::min(a.x,b.x)-radius));
            int right=std::min(w,int(std::max(a.x,b.x)+radius)+1);
            int top=std::max(0,int(std::min(a.y,b.y)-radius));
            int bottom=std::min(hgt,int(std::max(a.y,b.y)+radius)+1);
            for(int y=top;y<bottom;++y){
                float v=y+.5f-ay;
                for(int x=left;x<right;++x){
                    float u=x+.5f-ax;
                    float s=std::clamp((u*dx+v*dy)/length2,0.f,1.f);
                    float r=u-s*dx,t=v-s*dy;
                    float& d=distance[y*w+x];
                    d=std::min(d,r*r+t*t);
                }
            }
        };
        cairo_path_t* path=cairo_copy_path_flat(c);
        Point last{},first{};
        for(int i=0;i<path->num_data;i+=path->data[i].header.length){
            const auto* part=path->data+i;
            if(part->header.type==CAIRO_PATH_CLOSE_PATH){
                segment(last,first);last=first;
            }else{
                Point p{(part[1].point.x-x0)*samples,(part[1].point.y-y0)*samples};
                if(part->header.type==CAIRO_PATH_MOVE_TO)first=p;
                else segment(last,p);
                last=p;
            }
        }
        cairo_path_destroy(path);
        clip();
        const double upper=h(&Fold::top),lower=h(&Fold::bottom);
        Gradient tint(0,upper,0,lower);
        tint.at(0,0x531a40);tint.at(.32,0x933646);
        tint.at(.85,0xffebbb);tint.at(1,0xffefcc);
        cairo_surface_t* mask=cairo_image_surface_create(CAIRO_FORMAT_A8,w,hgt);
        if(cairo_surface_status(mask)!=CAIRO_STATUS_SUCCESS){
            cairo_surface_destroy(mask);
            throw std::runtime_error("Cannot allocate iris shading mask");
        }
        cairo_surface_flush(mask);
        auto data=cairo_image_surface_get_data(mask);
        int stride=cairo_image_surface_get_stride(mask);
        for(int y=0;y<hgt;++y){
            double v=unit((y0+(y+.5)/samples-upper)/(lower-upper));
            // Combined strengths of the dark upper lip and warm lower
            // reflection. The falloff meets the untouched amber smoothly.
            double strength=.5*(1.-unit(v/.32))+.064*unit((v-.32)/.53)
                            +.323*unit((v-.85)/.15);
            for(int x=0;x<w;++x){
                float q=1.f-std::sqrt(distance[y*w+x])/radius;
                data[y*stride+x]=std::uint8_t(255.*strength*q*q*(2.f-q)+.5);
            }
        }
        cairo_surface_mark_dirty(mask);
        Layer bind(c);
        cairo_set_source(c,tint.p);
        shift(x0,y0);scale(1./samples,1./samples);
        cairo_mask_surface(c,mask,0,0);
        cairo_surface_destroy(mask);
    }
    void draw(bool right) {
        const auto& e=g.box;
        double x=right?e.x:e.left,y=right?e.y:e.top,w=right?e.w:e.width,hg=right?e.h:e.height;
        Layer keep(c);
        double away=range(g.f,579.,591.);
        double incline=track(g.f,{{558,0},{573,0},{580,5},{588,-2},{596,-6},{603,-12},{607,-17},{635,-18},{641,-4}});
        shift(x+w*.5,y+hg*.5);
        rotate(incline*(right?.76:1.));
        scale(w/240.,hg/300.);shift(-120.,-150.);
        shift(0,-24);
        auto contour=[&](double n) {
            Layer fl(c);
            if(right){shift(240,0);scale(-1,1);}
            lid(n,right);
        };
        double t=g.open;
        if(t<7.999) {
            double extension=track(t,{{0,g.f<450?13.:8.4},{1,16.2},{2,22.5},{3,20},{4,17},{5,16},{6,13.7},{7,7},{8,0}});
            contour(extension);
            Gradient rim(0,h(&Fold::top)-extension,0,h(&Fold::bottom)+extension);
            rim.at(0,0x67567b);rim.at(.46,0x443557);rim.at(.72,0x362b49);rim.at(1,0x584260);
            if(style.flat)fill(0x302342);else fillEdge(rim,1.6,night);
        }
        if(t<.04){
            move(3,171);curve(78,166,169,166,239,171);stroke(2.6,0x0b0820);
            return;
        }
        contour(0);
        const double border=lerp(1.81,9.7,range(g.f,519,555));
        Gradient amber(96,137,208);
        amber.at(0,blend(style.iris,0xffffe3,.79));amber.at(.45,blend(style.iris,0xfff0c0,.37));
        amber.at(.7,blend(style.iris,0xe9994d,.39));amber.at(1,0x945343);
        if(style.flat)fillEdge(style.iris,border,night);else fillEdge(amber,border,night);
        contour(0);
        if(!style.flat && t>1.)shadeIris();else clip();
        double p=track(g.f,{{459,1.},{460,.88},{461,.763},{462,.666},{463,.553},
                     {464,.413},{465,.291},{466,.291},{467,.418},{468,.556},
                     {469,.683},{470,.782},{471,.89},{472,1.}});
        const double focus=range(g.f,511.,523.);
        double px=lerp(right?118.:123.,right?117.:130.,focus)+g.turn*(right?31.:34.)+(right?-1.:5.)*(1.-p);
        double py=lerp(right?169.:166.,176.,focus)-2.*(1.-p);
        if(g.f>522)px+=(right?2.6:14.)*range(g.f,522,554);
        px-=away*(right?21.:2.);
        double small=range(g.f,528.,558.);
        double rx=(right?65.1:64.2)*p*(1.-small*(right?.22:.27)+away*.06);
        double ry=(89.7+6.9*focus-14.6*small)*p;
        if(g.f>511.){
            // The apertures contract on different centres. In particular,
            // the near pupil drops before its exposed width starts to fall.
            Point travel=right?motion(g.f,{{511,0,0},{512,-.5,2.5},{514,-.5,0},
                {516,-2,-1.5},{518,-.5,2.5},{522,-.5,1},{524,1,.5},{526,0,2},
                {530,-.6,0},{534,-1,1},{538,-2.5,1},{542,-.5,-.5},{548,-1.5,-2}}):
                motion(g.f,{{511,0,0},{512,0,7},{514,-4.5,10},{516,-4.5,7.5},
                {518,-4.5,9},{522,-3,5},{524,-3,3.5},{526,-1.5,0},{530,.5,1.5},
                {534,-.5,3},{538,-.5,1},{542,0,1},{548,-1,.5}});
            px+=travel.x*240./w;py+=travel.y*300./hg;
            rx*=track(g.f,{{511,1},{512,right?.977:1.022},{514,1.018},{516,.954},
                {518,.931},{522,.878},{526,.859},{532,.89},{536,.841},{542,.953},{548,.926}});
            ry*=track(g.f,{{511,1},{512,1.058},{514,1.08},{516,1.05},{518,1.083},
                {522,1.01},{526,.92},{532,1.018},{536,1.01},{542,1.06},{548,1.13}});
        }
        oval(px,py,rx,ry,right?3.:-2.);
        if(style.flat)fill(0x0c0a24);
        else{
            Gradient black(px+14,py-22,104*p);
            black.at(0,0x08071a);black.at(.67,0x100b22);black.at(1,0x2b1931);fill(black);
        }
        if(!style.glints)return;
        const double q=1.-.27*range(g.f,539.,550.);
        if(q<=.001)return;
        const double point=(right?113.:127.)-(right?15.:12.)*range(g.f,541.,550.);
        const double wedge=lerp(11.,47.,range(t,.1,4.5))*(right?.79:1.);
        const double apex=(right?172.5:166.7)+(right?-1.:.47)*(1.-range(t,1,4))+6.*focus;
        const double width=lerp(.33,1.,range(t,0,1.45));
        move(-16,apex-wedge-8);line(point*width,apex);line(-16,apex+.73*wedge);close();
        if(style.flat)fill(0xffffec,q);
        else{
            Gradient light(-8,apex,point*width,apex);
            light.at(0,0xfffef4,.97*q);light.at(.68,0xfffffb,q);light.at(1,0xfffff5,q);fill(light);
        }
    }
};
} // namespace owl
