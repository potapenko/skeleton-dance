#pragma once
#include "bone.hpp"

namespace flight {

// All coordinates below are in the space of the turning cranium.
// Positive turn is to screen left. The open mouth also lifts the brow.
struct Expression : Enamel {
    explicit Expression(cairo_t* ctx,const Style& style,bool mirrored)
        :Enamel(ctx,style,{(style.fromRight()!=mirrored)?9.:-9.,6.},41,81){}
    void socket(Point at,double w,double h,double lean,double outer){
        Layer local(c);shift(at.x,at.y);scale(w,h);
        move(-1,-.23+lean);
        curve(-1.01,-.93+lean,-.71,-1.1+lean,.18,-.97-lean*.62);
        curve(.83,-.9-lean,1.,-.81-lean,1.,-.29-lean);
        curve(1.,.22-lean,.45+outer,1.,.06+outer,1.);
        curve(-.38+outer,1.03,-.96,.21+lean,-1,-.23+lean);
        close();recess();
    }
    void play(const Action& a){
        const double yaw=std::abs(a.turn()),tip=range(yaw,.5,1.);
        const double open=a.jaw(),snap=a.chatter(),sink=a.fold(),g=a.gesture();
        const double bow=range(g,4.,8.);
        const double shiftEye=2.1*sink-3.8*open-.7*snap+4.45*bow;
        const double cheek=37.+.6*sink-3.8*open-4.5*snap;
        const double dx=track(yaw,{{0,0},{.5,-7.4},{1,-13.1}});
        const double dy=track(yaw,{{0,0},{.5,-.86},{1,-4.8}});
        const double jawY=54.8-.92*sink-4.6*tip+18.3*open+10.5*snap+5.1*bow;
        const double upper=43.6-2*sink-1.*snap-3.4*open+dy+3.4*bow;
        const double width=13.35+1.4*sink-.82*open-1.3*tip-.9*bow;
        const double lower=upper+1.96-.8*sink+23.98*open+15.6*snap;
        const double extra=1.6*tip+.57*snap-.82*bow;
        const double hinge=cheek+dy-1.;
        const double e=23.15+extra;
        // The two corners are shared between the cheek and mandible.
        const double left=dx-width,right=dx+width;
        const double loose=open+.9*snap;
        move(left-1.,hinge);
        curve(left-1.9,hinge+5.,left-1.8+1.9*loose,jawY-3.,left+3.+3*loose,jawY-1.);
        curve(dx-4.,jawY+.45,dx+7.,jawY+1.,right-3.-3*loose,jawY-1.);
        curve(right+2.-1.6*loose,jawY-2.,right+2.,hinge+5.,right+1.,hinge);
        close();surface();
        move(left-.36,upper-1.6);curve(dx-7,upper-2.,dx+5,upper-3.,right+.85,upper-3.0);
        curve(right+.91-1.46*loose,upper+2.,right+.5-1.61*loose,lower-.4,right-.4-1.72*loose,lower+.92-2.*loose);
        curve(dx+4.,lower+1.1+loose,dx-6.,lower+1.+loose,left+.3+1.7*loose,lower+.3-2.*loose);
        curve(left-.8+1.65*loose,lower-1.,left-.8+1.69*loose,upper-1.,left-.36,upper-1.6);close();recess();
        // At full profile the cheek turns under the ear end of the
        // skull, exposing the neck behind a short hook and the nasal tip.
        move(-e,19.);
        curve(-e,6.+2.*bow,-13.-tip+2.*bow,-.2,1.,0.);
        curve(15.-2.6*bow,-.75,e+1.,6.5+1.9*bow,e,18.);
        curve(e-.7,24.,e-.4,29.-tip*3.,e-3.6,32.-tip*1.6);
        curve(e-6.,cheek+1.-3*tip,right+9.,hinge-6.*tip,right+1.,hinge+1.);
        line(right,upper-.05);
        curve(dx+6.,upper+1.4,dx-6.,upper+1.1,left,upper+.4);
        line(left-1.,hinge+1.);
        curve(-19.-9*yaw,hinge+.45,-22.-4*tip,hinge-1.4,-21.-3*tip,hinge-5.);
        curve(-21.-tip,25.,-23.,24.,-e,19.);
        close();surface(1.08);
        if(!light.flat){
            move(-17,10);curve(-10,-.4,11,-2,18,7);curve(6,3,-7,4,-17,10);fill(0xfffff4,.47);
            halo({light.fromRight()?9.:-9.,7},11,4,0xffffff,.28);
        }
        const double farX=track(yaw,{{0,-9.4},{.5,-16.4},{1,-22.1}});
        const double nearX=track(yaw,{{0,9.2},{.5,.5},{1,-12.55}})-1.1*bow;
        double row=29.+shiftEye-1.85*sink+1.45*open+1.47*snap-.05*bow;
        double h=6.2+.16*sink+.11*open+.32*bow;
        socket({farX,row+.67*snap+.35*sink-2.15*yaw},7.51+.4*open-4.71*tip-1.16*yaw+.71*bow,
               h-1.52*tip,-.19-.13*snap-.31*tip+.35*open,.08);
        socket({nearX,row-.81*snap-1.6*yaw+(a.turn()>0?1.33*tip:0.)},7.67+.44*open-.62*tip+.62*bow,
               h+.12,.16+.15*snap-.31*tip-.28*open,-.04);
        const double nose=dx-1.2*yaw-4.1*tip;
        double noseY=32.3+shiftEye-1.6*yaw-1.8*sink+1.2*snap-2.8*bow-1.05*open;
        auto drawNose=[&](){
            Layer turn(c);shift(nose,noseY);scale(1.-.43*tip,1.-.29*tip);
            move(-.15,0.);curve(-1.94,.1,-2.4,3.3,-4.72,6.9);
            curve(-7.4,11.,-2.97,10.,-.7,8.6);
            curve(1.,7.9,5.7,12.5,5.3,8.3);
            curve(5.,6.,2.18,.12,-.15,0);close();recess();
        };
        drawNose();
        if(tip>.03){
            oval(left+.45,hinge-1,2.5*tip,1.99*tip);surface(.87*tip);
            move(right,hinge+3.);curve(right+3.,hinge+2.,right+4.,hinge-3.,right+11.,hinge-3.);
            stroke(1.09*tip,pen);
        }
        // Teeth are suggested by interrupted ink strokes in the small
        // drawings. The empty corners widen independently of the jaw.
        const double section[]={-1.,-.76,-.38,.035,.44,.82,1.};
        for(int i=0;i<6;++i){
            double x=dx+width*section[i], z=dx+width*section[i+1];
            double bias=.8*std::abs(section[i])+section[i]*dy*.13;
            double y=upper+.8-bias+2.69*open+(.98*snap*(i%2))+.95*open*(i%2);
            double v=lower-.16-bias+.75*snap*(i%2);
            double jut=i==2?.68:(i==4?.28:0.);
            // Bring every root into the upper jaw on the long calls.
            // In the corners, taper the side teeth inside the hinge.
            double inward=(i==0?1.:i==5?-1.:0.)*loose;
            double rise=open*3.1;
            move(x+.26,y-2.8-rise);line(x+.09+inward*.25,y-.15);
            curve(x+.37,y+.84-jut,z-.49,y+.65,z-.16,y-.17);
            line(z-.19,y-2.38-rise);close();surface(0.);
            v-=1.8*loose*std::abs(section[i]);
            if(i==0)x+=1.24*loose;
            if(i==5)z-=1.24*loose;
            move(x+.11,v+2.98);line(x+.28,v+.11);
            curve(x+1.,v-.54,z-1.,v-.34,z-.23,v+.04);
            line(z-.13,v+3.1);close();surface(0.);
            if(i){
                double tall=i==1||i==5?2.7:4.1;
                lineTo({x+.08,y-3.5-(i%2)*.67},{x-.62*tip,y+.83},1.1,pen);
                lineTo({x-.3,v+.07},{x-.81*tip+.36,v+tall},1.06,pen);
            }
        }
        if(open>.03)drawNose();
        double seal=1.-range(open+snap,0.,.17);
        if(seal>0.){
            const double rim=upper+1.16;
            move(left-.4,rim-1.2);curve(dx-8,rim+.1,dx+6,rim+.25,right+.55,rim-1.);
            stroke(seal*(2.15-.91*sink),pen);
        }
    }
};

inline void head(cairo_t *ctx,const Style& s,const Action& a){
    const double turn=a.turn();
    double x=235.2+track(turn,{{-1,16},{-.5,8.2},{0,0},{.5,-4.4},{1,-13.5}});
    x+=a.chatter()*1.87+range(a.gesture(),5.,8.)*.59;
    double y=track(a.gesture(),{{0,66.7},{1,70},{2,76},{3,80},{4,85.3},
            {5,90.8},{6,99.1},{7,106.4},{8,114.15}});
    y-=a.jaw()*9.+a.chatter()*4.45+std::abs(turn)*1.9;
    Layer local(ctx);cairo_translate(ctx,x,y);
    if(turn<0.)cairo_scale(ctx,-1,1);
    cairo_rotate(ctx,rad*(a.chatter()*-1.55+std::abs(turn)*(turn<0.?1.2:2.)));
    Expression(ctx,s,turn<0.).play(a);
}
} // namespace flight
