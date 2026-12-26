#pragma once
#include "scene.hpp"
#include <vector>

namespace playphraseme::relief {

// Both signed books contain these same 78 loops on the meeting drawing.
// Repair in the drawing space, before the upper gate and local motion.
// All other contours still use their own knots, illumination and masks.
using StepLoop = std::vector<Point>;
using StepPaths = std::vector<StepLoop>;

struct StepMark { double x,y,r; };

// The centre is measured halfway along the stroke. Keep the two sides
// in the winding of the other outer edges and taper into each end.
inline StepLoop stepEdge(StepMark a,StepMark middle,StepMark b){
    Point u{a.x,a.y},v{b.x,b.y};
    Point h=Point{middle.x,middle.y}*2.-(u+v)*.5;
    constexpr int count=12;
    StepLoop ring(2*count+4);
    for(int i=0;i<=count;i++){
        double t=double(i)/count,s=1.-t;
        Point p=u*(s*s)+h*(2*s*t)+v*(t*t);
        Point d=normal((h-u)*s+(v-h)*t);
        double r=a.r*s*s+(4.*middle.r-a.r-b.r)*s*t+b.r*t*t;
        ring[i]=p+d*r;
        ring[2*count+2-i]=p-d*r;
        if(i==0)ring.back()=u+Point{-d.y,d.x}*(r*.65);
        if(i==count)ring[count+1]=v+Point{d.y,-d.x}*(r*.82);
    }
    return ring;
}

inline void sharedStep(StepPaths& paths){
    if(paths.size()!=78 || paths[40].size()!=37 || paths[57].size()!=44 ||
       paths[66].size()!=27 || paths[68].size()!=30)
        throw std::runtime_error("Unexpected upper limbs on the diving pose");

    // On the near bend a thin stroke runs past the upright return.
    // The dark notch below it is the gap to the next joint.
    auto& bend=paths[57];
    bend[15]={204.,42.8}; bend[16]={202.25,36.36}; bend[17]={199.98,36.35};
    paths[40][14]={164.55,54.7};
    paths[40][15]={162.2,54.7};

    // The lower hanging foot is turning. The pale outer line starts
    // lower and falls farther than the other two.
    // The ankle bends across the short heel. A dark crease enters
    // from the left, but does not cut through the outside of the joint.
    paths[38]={{196.8,57.4},{195.8,58.6},{196.1,62.2},{197.4,62.9},
               {199.2,62.9},{199.9,64.1},{198.6,64.9},{195.6,65.3},
               {194.5,67.3},{193.25,69.7},{193.7,70.8},{196.2,69.9},
               {199.5,70.1},{200.5,71.7},{201.1,70.2},{200.9,64.8},
               {200.6,59.65},{200.1,57.8},{198.6,57.3}};
    paths[30]=stepEdge({194.,72.,.65},{195.6,82.,1.15},{197.7,91.8,.43});
    paths[29]=stepEdge({197.4,72.1,.92},{199.95,84.3,1.09},{201.95,96.45,.56});
    paths[26]=stepEdge({201.15,73.9,.48},{203.75,85.6,.91},{206.3,97.95,1.05});
    paths[27]=stepEdge({184.,76.1,.44},{183.7,78.5,.77},{183.8,80.8,.37});

    // At y48 the core of the upper hanging foot is weakest on the
    // middle stroke. The one nearer the wrist finishes above it.
    paths[47]=stepEdge({226.9,34.85,.43},{231.1,43.65,1.06},{235.5,52.1,.73});
    paths[44]=stepEdge({229.45,32.4,.55},{234.45,43.,.86},{239.6,53.45,.86});
    paths[50]=stepEdge({234.2,31.6,1.78},{238.2,41.6,1.88},{242.55,51.65,.94});

    // The far oblique shaft is visible uninterrupted to the small
    // knob. The second knob has its own rim under the nearer shin.
    paths[63]=stepEdge({229.7,10.65,.59},{241.5,18.25,1.12},{253.6,25.94,1.05});
    paths[55].clear();

    // The other shin enters at the top edge. Do not translate a
    // cropped cap into the sky on the first moving exposure.
    auto& shin=paths[68];
    shin[0]={239.44,.10}; shin[1]={243.86,4.5};
    shin[28]={247.9,2.73}; shin[29]={243.53,.10};
    auto& reach=paths[66];
    reach[15]={283.3,20.2}; reach[16]={281.1,21.6}; reach[17]={281.2,24.7};

    // Three crests can be read through x358. Beyond that column
    // the ends converge. Only the middle light reaches the outer bend.
    paths[62]=stepEdge({336.05,5.7,.45},{348.1,10.75,.85},{360.35,17.04,.58});
    paths[64]=stepEdge({336.2,9.8,1.17},{350.4,15.55,1.26},{363.75,22.07,.86});
    paths.push_back(stepEdge({331.8,13.14,.67},{346.4,17.70,.84},{361.15,24.0,.74}));
}

} // namespace playphraseme::relief
