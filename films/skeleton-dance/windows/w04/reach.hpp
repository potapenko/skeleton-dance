#pragma once
#include "fingers.hpp"

namespace wood {
struct Shoot {
    Point foot,h,k,leaf;
    double roll,radius=11.;
};
inline Shoot tendril(int key){
    switch(key){
    case 996:return {{180,82},{183,79},{186,64},{186,56},-87,0.};
    case 997:return {{193,94},{207,81},{214,60},{216,36},-84,3.};
    case 998:return {{203,99},{224,77},{242,44},{229,15},-117,7.};
    case 999:return {{214,101},{249,81},{275,57},{263,20},-99,10.};
    case 1000:return {{196,112},{220,108},{241,82},{245,56},-84,11.5};
    case 1001:return {{178,104},{203,99},{217,85},{232,69},-55,12.7};
    case 1002:return {{151,91},{171,93},{193,83},{216,71},-34,13.6};
    case 1003:return {{139,70},{167,66},{188,63},{215,58},2,13.6};
    case 1004:return {{122,62},{146,41},{177,44},{201,49},10,13.};
    case 1005:return {{113,60},{137,47},{167,36},{195,38},-9,13.};
    case 1006:return {{118,55},{138,35},{158,29},{178,31},1,13.};
    case 1007:return {{106,54},{135,27},{152,24},{181,20},-11,12.};
    case 1008:return {{98,58},{125,22},{152,14},{181,16},8,12.};
    case 1009:return {{96,51},{119,22},{151,3},{177,6},7,12.};
    case 1010:return {{94,45},{120,11},{150,-7},{176,-4},5,11.};
    case 1011:return {{98,43},{120,5},{145,-21},{174,-21},6,11.};
    case 1012:return {{102,32},{118,-11},{161,-40},{181,-44},6,11.};
    case 1019:return {{131,52},{112,18},{99,-32},{102,-59},-112};
    case 1020:return {{144,69},{129,38},{107,12},{114,-21},-110};
    case 1021:return {{157,86},{161,55},{116,30},{114,3},-117};
    case 1022:return {{153,117},{178,81},{150,48},{132,27},-133};
    case 1023:return {{158,120},{191,88},{153,48},{144,29},-121};
    case 1024:return {{161,124},{192,87},{169,61},{156,35},-112};
    case 1025:return {{165,124},{185,91},{177,70},{169,45},-107};
    case 1026:return {{167,120},{195,96},{182,65},{176,55},-107};
    case 1027:return {{169,124},{195,93},{195,77},{188,60},-108};
    case 1028:return {{178,120},{199,106},{202,80},{201,67},-85};
    case 1029:return {{187,119},{203,99},{206,84},{209,68},-80};
    case 1030:return {{184,127},{224,108},{222,83},{221,69},-83};
    case 1031:return {{194,126},{209,119},{218,103},{226,78},-72,9};
    case 1032:return {{186,130},{211,123},{216,110},{229,82},-60,9};
    case 1033:return {{163,124},{200,119},{208,109},{228,88},-43};
    case 1034:return {{159,114},{187,117},{206,111},{231,97},-33};
    case 1035:return {{154,106},{188,106},{201,108},{223,95},-24,12.};
    case 1036:return {{140,89},{161,77},{194,91},{215,85},-6,14.};
    case 1037:return {{137,78},{157,68},{180,75},{202,75},4.,13.};
    case 1038:return {{121,71},{144,50},{178,54},{202,60},13.};
    case 1039:return {{120,63},{141,54},{175,49},{199,56},15.};
    case 1040:return {{119,59},{149,48},{165,43},{199,54},16.};
    case 1041:return {{113,51},{139,40},{172,42},{201,51},20.};
    case 1042:return {{111,45},{145,31},{176,41},{204,47},22.};
    case 1043:return {{104,37},{136,22},{173,29},{198,43},26.};
    case 1044:return {{104,31},{132,16},{175,24},{198,41},32.};
    case 1045:return {{103,23},{136,-5},{168,15},{195,37},43.,10.};
    case 1046:return {{96,18},{121,-14},{162,11},{191,32},40.,9.3};
    case 1047:return {{99,18},{130,-5},{165,14},{194,34},45.,9.6};
    case 1048:return {{94,16},{122,-10},{176,11},{197,38},50.,9.4};
    case 1049:return {{92,16},{118,-8},{161,3},{192,34},46.,10.};
    case 1050:return {{92,9},{119,-12},{157,9},{190,21},32.,10.};
    case 1051:return {{76,-2},{113,-35},{132,-34},{181,-6},32.,10.};
    default:return {{88,-6},{103,-23},{134,-30},{153,-39},28.,0.};
    }
}

struct Reach: Brush {
    using Brush::Brush;
    void joint(Point p,double x,double y,double turn) {
        Layer keep(c);
        shift(p.x,p.y);rotate(turn);scale(x,y);
        move(-1.,0.);curve(-.92,-.61,-.52,-.96,.02,-1.05);
        curve(.57,-1.08,.91,-.57,1.,-.1);curve(1.11,.46,.49,1.,.08,1.);
        curve(-.55,1.09,-1.07,.48,-1.,0.);fill(white);
    }
    void finger(const Digit& a,const Digit& b,double f,double inertia,bool thumb,double curl=0.) {
        double r=lerp(a.radius,b.radius,f);
        if(r<.05)return;
        Point nodes[]={mix(a.root,b.root,f),mix(a.knuckle,b.knuckle,f-.3*inertia),
            mix(a.outer,b.outer,f-.58*inertia),mix(a.nail,b.nail,f-.88*inertia),
            mix(a.tip,b.tip,f-inertia)};
        double w[]={r*.95,r*.84,r*(thumb?1.16:1.06),r*.9,r*lerp(a.taper,b.taper,f)};
        for(int i=0;i<4;++i){
            auto p=nodes[i],q=nodes[i+1];
            double amount=thumb?.145:.153;
            Point h=p+(q-nodes[std::max(0,i-1)])*amount;
            Point k=q-(nodes[std::min(4,i+2)]-p)*amount;
            // The crooked twig has a second bend between its last two
            // swellings. Preserve the little return even at full spread.
            if(thumb && i>=1){
                double size=std::hypot(q.x-p.x,q.y-p.y);
                Point crook=normal(q-p)*(std::min(1.,size/17.)*(i==1?2.16:i==2?-3.24:1.32));
                h=h+crook;k=k+crook;
            }
            double cut=thumb && i>0?.79:1.;
            double first=w[i]*cut,last=w[i+1]*cut;
            if(i==3 && curl>0.){
                // As the thumb rolls over, the lower end of the
                // opposite finger dips below it before turning up.
                if(thumb){
                    h.y-=1.17*curl;
                    k.y-=.92*curl;
                    first+=1.25*curl;
                    last+=2.1*curl;
                }else{
                    h.y+=2.04*curl;
                    k.y+=4.4*curl;
                    last+=2.13*curl;
                }
            }
            band(p,h,k,q,w[i],first,last,w[i+1],10);
            fill(white);round(q,w[i+1]*(thumb && i<3?1.22:i==1?1.07:1.),white);
        }
    }
    // The outer bend twists inwards on the squeeze. Both ends of the
    // opening move with the pair of joints and close into the next view.
    void jointGap(const Hand& a,const Hand& b,double t,double lag,double pinch,double slit){
        auto center=[](const Hand& h,Point Digit::*site) {
            return mix(h.middle.*site,h.ring.*site,.5);
        };
        auto pair=[&](Point Digit::*site,double u){
            return mix(center(a,site),center(b,site),u);
        };
        auto root=pair(&Digit::knuckle,t-.3*lag);
        auto bend=pair(&Digit::outer,t-.58*lag);
        auto nail=pair(&Digit::nail,t-.88*lag);
        band(root,mix(root,bend,.58)+Point{1,0},bend+Point{1.4,-1},nail,3.,4.6,4.5,3.95);
        fill(white);
        round(nail,4.97,white);
        Layer opening(c);
        cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
        auto at=[&](Point full,Point start){
            return full*pinch+start*slit+Point{238.7,85.7}*(1.-pinch-slit);
        };
        m(at({236.9,80.2},{248.1,85.8}));
        this->b(at({238.5,79.1},{249.,85.5}),at({239.2,82.9},{249.85,86.8}),
                at({242.23,85.64},{250.2,88.24}));
        this->b(at({245.7,88.2},{250.6,89.5}),at({245.34,97.9},{250.,90.4}),
                at({243.4,100.6},{249.7,90.5}));
        this->b(at({242.3,96.9},{249.,90.4}),at({238.9,94.6},{248.5,89.8}),
                at({240.2,92.1},{248.16,88.6}));
        this->b(at({243.8,85.7},{247.6,87.1}),at({236.1,84.1},{247.6,86.1}),
                at({236.9,80.2},{248.1,85.8}));
        close();fill(white,1.-.32*slit);
    }
    void draw(const Cue& time,bool flat,bool dynamics) {
        int a=limbPhase(time.drawing),b=limbPhase(time.drawing+!time.held);
        if(!a && !b)return;
        if(!a)a=b;
        if(!b)b=a;
        auto l=bend(a),r=bend(b);
        double u=time.phase(),t=lerp(u,ease(u),.37);
        double lag=dynamics?.175*u*(1.-u):0.;
        Point root=mix(l.base,r.base,t),elbow=mix(l.elbow,r.elbow,t),wrist=mix(l.wrist,r.wrist,t);
        double fat=lerp(l.thick,r.thick,t),turn=lerp(l.roll,r.roll,t);
        auto hand=grasp(a),next=grasp(b);
        Layer keep(c);
        cairo_rectangle(c,0,0,360,211);clip();
        Gradient bark(147,20,218,192);
        double gust=window(time.pose(),987.,1001.,1040.,1046.);
        bark.at(0,0x09081e);bark.at(.61,blend(0x09081e,0x18102f,flat?0.:gust));
        bark.at(1,0x09081e);
        silhouette([&]{
            band(root,mix(l.p,r.p,t),mix(l.q,r.q,t),elbow,
                 fat*1.06,fat*.98,fat*1.01,fat*.97,38);fill(white);
            band(elbow,mix(l.r,r.r,t),mix(l.s,r.s,t),wrist,
                 fat*.97,fat*1.2,fat*.92,fat*.94,38);fill(white);
            double knot=lerp(l.knob,r.knob,t);
            joint(elbow,15.8*knot,10.66*knot,turn);
            auto x=tendril(a),y=tendril(b);
            if(x.radius>0 || y.radius>0){
                Point at=mix(x.leaf,y.leaf,t-lag);
                double size=lerp(x.radius,y.radius,t);
                m(mix(x.foot,y.foot,t));this->b(mix(x.h,y.h,t),mix(x.k,y.k,t-lag*.5),at);
                stroke(1.36,white);
                if(size>.04)joint(at,size,size*.503,lerp(x.roll,y.roll,t-lag));
            }
            if(a<1000 && b<1000)return;
            joint(wrist,lerp(hand.width,next.width,t),lerp(hand.depth,next.depth,t),
                  lerp(hand.angle,next.angle,t));
            // Overlapping bases make up the palm. The irregular swell
            // precedes the joints and travels with the curl.
            joint(wrist+Point{-8.,-4.},10.,8.7,27.);
            auto curl=[](int k){return k==1048?1.:0.;};
            double pinch=lerp(curl(a),curl(b),t);
            finger(hand.thumb,next.thumb,t,lag,true,pinch);
            finger(hand.index,next.index,t,lag*.94,false,pinch);
            finger(hand.middle,next.middle,t,lag,false);
            finger(hand.ring,next.ring,t,lag*1.06,false);
            finger(hand.last,next.last,t,lag*1.13,false);
            auto toe=[](int phase){return phase==1046?1.:0.;};
            double angle=lerp(toe(a),toe(b),t);
            if(angle>0.){
                Point p=mix(hand.thumb.nail,next.thumb.nail,t-.88*lag);
                Point q=mix(hand.thumb.tip,next.thumb.tip,t-lag);
                Point k=mix(p,q,.52)-Point{4.6,0.}*angle;
                band(p,p+Point{1.,5.},k-Point{1.,2.},k,4.,3.,3.,3.6);fill(white);
                band(k,k+Point{0,4},q-Point{3,0},q,3.6,4.,3.,2.7);fill(white);
            }
            // When the joints lie on top of one another, just a hair
            // of sky remains above the two longer cuts at the palm.
            auto outside=[](int k){return k==1047?1.:0.;};
            double slit=lerp(outside(a),outside(b),t);
            if(slit>0.){
                // Bring the swollen knuckles together before cutting
                // the two long openings along their moving edges.
                auto palm=[](const Hand& h){return mix(h.index.knuckle,h.ring.knuckle,.5);};
                Point at=mix(palm(hand),palm(next),t-.3*lag);
                double spread=1.-std::pow(1.-slit,3.);
                joint(at-Point{10.,2.},20.2*spread,10.4*spread,14.);
                joint(at,8.5*spread,9.67*spread,19.);
                auto web=[](const Hand& h){return mix(h.index.outer,h.middle.knuckle,.5);};
                Point outer=mix(web(hand),web(next),t-.43*lag);
                joint(outer+Point{1.42,.37},6.58*spread,5.38*spread,17.);
                joint(at+Point{4.58,-3.},6.65*spread,4.58*spread,23.);
                joint(wrist+Point{34.,-10.3},8.6*slit,3.55*slit,12.);
            }
            if(pinch>0.){
                Layer slot(c);
                // The wood fills the underside of the bent joins before
                // the two separations below open along their common arc.
                double overlap=1.-std::pow(1.-pinch,4.);
                joint(wrist+Point{27.4,4.9},16.4*overlap,8.15*overlap,13.);
                auto crossing=[](const Hand& h){return mix(h.index.knuckle,h.middle.knuckle,.5);};
                joint(mix(crossing(hand),crossing(next),t-.3*lag),6.8,3.66,21.);
                auto upper=[](const Hand& h){return mix(h.middle.knuckle,h.ring.knuckle,.5);};
                joint(mix(upper(hand),upper(next),t-.3*lag),5.4,3.8,10.);
                jointGap(hand,next,t,lag,pinch,slit);
                Point p=wrist+Point{29.8,-8.2};
                cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
                oval(p.x,p.y,3.85*pinch,.69*pinch,-2.);fill(white);
            }
            // A short opening between the middle and outer finger
            // travels down to the nail as they swing into the squeeze.
            if(slit>0. && !pinch){
                Layer slot(c);
                if(a==1046){
                    auto knuckle=[](const Hand& h){return mix(h.index.outer,h.middle.outer,.5);};
                    auto end=[](const Hand& h){return mix(h.index.nail,h.middle.nail,.5);};
                    Point p=mix(knuckle(hand),knuckle(next),t-.58*lag);
                    Point q=mix(end(hand),end(next),t-.88*lag);
                    band(p-Point{4,6},p+Point{2,-3},q+Point{1,-3},q,4.1,4.6,4.7,4.);
                    fill(white);round(q,4.,white);
                    cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
                    double u=slit*(1.45-.45*slit);
                    Point top=mix({238.,63.},{248.2,85.9},u);
                    Point toe=mix({250.1,94.3},{249.95,90.4},u);
                    band(top,mix({244.,64.},{248.53,86.5},u),
                         mix({252.5,84.},{249.5,89.4},u),toe,
                         .59,lerp(1.78,1.36,u),lerp(2.26,1.21,u),.44);
                    fill(white,1.-.32*u);
                }else{
                    cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
                    oval(249.,88.1,1.18,2.52,-19.);fill(white,.68);
                }
            }
            // The terminal bends overlap in projection. Keep the
            // last fine apertures between the bases of the digits.
            if(a>=1045 && b>=1045 && a<=1050 && b<=1050){
                struct Slot {Point left,right;double half;};
                auto seams=[](int i){
                    using Pair=std::array<Slot,2>;
                    switch(i){
                    case 1045:return Pair{{{{221,69},{241,73},.91},{{223,77},{242,82},1.17}}};
                    case 1046:return Pair{{{{218,53},{230,50},1.1},{{218,62},{239,60},1.25}}};
                    case 1047:return Pair{{{{217.9,62},{238.75,64.4},1.22},{{214,68.6},{235.46,73.28},1.35}}};
                    case 1048:return Pair{{{{219,68.4},{234.45,70.5},1.19},{{217.21,75.24},{229.6,79.74},.94}}};
                    case 1049:return Pair{{{{217,61},{228,63},1.08},{{214,66},{232,74},1.32}}};
                    default:return Pair{{{{209,53},{226,50},.33},{{209,57},{229,58},.45}}};
                    }
                };
                Layer openings(c);
                cairo_set_operator(c,CAIRO_OPERATOR_DEST_OUT);
                for(int i:{0,1}){
                    auto x=seams(a)[i],y=seams(b)[i];
                    auto p=mix(x.left,y.left,t),q=mix(x.right,y.right,t);
                    auto span=lerp(x.half,y.half,t);
                    Point m=normal(q-p)*(i==0?-.42:1.);
                    double end=.25+.63*slit+.23*pinch;
                    band(p,mix(p,q,.23)+m,mix(p,q,.69)+m,q,
                         span*.36,span*(1.8-.75*slit),span*(1.12+.47*slit),span*end);
                    fill(white);
                    if(pinch+slit>0.){
                        round(p,span*.36*(pinch+slit),white);
                        round(q,span*end*(pinch+slit),white);
                    }
                }
            }
            // The little splinter on the inner prong is only exposed on
            // the descent against the left tuft.
            double show=lerp(a==1038?1.:0.,b==1038?1.:0.,t);
            if(show>0.){
                auto p=mix(hand.thumb.knuckle,next.thumb.knuckle,t-lag*.3);
                band(p+Point{2,-7},p+Point{-1,1},p+Point{-7,2},
                     p+Point{-16,3}*show,2.,1.,.9,.31);fill(white);
            }
        },bark,{.58,.91},0xffdcaf,flat?0.:.28*gust);
    }
};
} // namespace wood
