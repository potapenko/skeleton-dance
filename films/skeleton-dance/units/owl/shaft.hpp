#pragma once
#include "gaze.hpp"

namespace owl {
// One flexible feather in a side projection. The attachment is concealed
// by the overlapping vane above it. Length and stiffness are estimates.
// All observed contours stay pinned to the original exposure times.
struct Shaft {
    Point root{},tip{};
    double length=0.,angle=0.,rest=0.;
    static Point axis(double angle,double side){
        return {side*std::sin(angle),std::cos(angle)};
    }
    static Shaft follow(const Cue& time,bool right,size_t index,Point from,Point to,
                        Point observed,double spread,double stiffness=1.) {
        const double side=right?1.:-1.;
        const double len=7.7+.38*index+.42*(right?1.:0.);
        const double bend=.504+.062*std::cos(.94*index)+.042*spread;
        Shaft feather{observed-axis(bend,side)*len,observed,len,bend,bend};
        double s=time.phase(),span=time.interval/60.;
        Point travel=to-from;
        if(!s||s>=1||std::hypot(travel.x,travel.y)<1e-7||stiffness==0.)return feather;
        // First bending mode of a tapered shaft. Its angular inertia scales
        // with the square of the length. A rapid movement of the supporting
        // body exerts a torque in the opposite direction at the free end.
        const double mass=.11*len;
        const double inertia=mass*len*len/3.;
        const double spring=1.02e6*stiffness/len;
        const double friction=2.*.71*std::sqrt(spring*inertia);
        const int steps=24*time.interval;
        const double dt=span/steps;
        double q=0,omega=0,position=0;
        for(int i=0;i<steps;++i) {
            double u=(i+.5)/steps;
            double rootAcceleration=(6.-12.*u)/(span*span);
            Point tangent{side*std::cos(bend+q),-std::sin(bend+q)};
            double force=-.46*mass*len*rootAcceleration*(travel.x*tangent.x+travel.y*tangent.y);
            double torque=force-spring*q-friction*omega;
            omega+=dt*torque/inertia;
            q+=dt*omega;
            if(i+1==time.step*24)position=q;
        }
        // Remove the endpoint residual with the two Hermite constraints.
        // The shaft remains attached and cannot lengthen under acceleration.
        double deflection=position-ease(s)*q-s*s*(s-1)*span*omega;
        feather.angle+=.148*std::tanh(deflection/.148);
        feather.tip=feather.root+axis(feather.angle,side)*len;
        return feather;
    }
};
} // namespace owl
