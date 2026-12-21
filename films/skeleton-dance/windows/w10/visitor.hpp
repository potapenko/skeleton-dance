#pragma once
#include "expression.hpp"

namespace flight {

// Screen-side ownership follows the elbow through the crossing. The
// wrist can travel out of the opposite side of the frame in the rush.
struct Performance : Bones, Action {
    cats::Visitor pilot;
    const double g,dim,beat;
    explicit Performance(cairo_t* ctx,const Style& s,double when)
        :Bones(ctx,s),Action(when),pilot(ctx,s,when),g(gesture()),dim(shade()),beat(chatter()){}

    void glance(){
        double q=turn();
        pilot.spine();
        double profile=std::abs(q);
        if(profile>0) {
            // The hook under the back of the skull leads into a short
            // diagonal neck when the chin clears the centre of the ribs.
            Point seat={235.-3.8*q,112};
            Point base={235.-9.*q,93};
            pilot.bone(base,seat,8.2,1.8*q);
            pilot.bone({235.-4*q,108},{235.+19*q,92},4.8,-2.1*q);
            pilot.knuckle({235.+19*q,92},3.8,21);
        }
        {
            Layer local(c);
            shift(-3.8*q,0);
            pilot.chest();
        }
        // Upper arms pivot in front of the ribs. During the turn
        // the skull hides the far shoulder and the elbow follows late.
        pilot.pair([&](bool other){
            double r=other?-q:q;
            auto top=motion(r,{{-1,214,86},{-.5,205,86},{0,203.2,85.7},
                               {.5,208,86},{1,218,85}});
            auto bend=motion(r,{{-1,226,142},{-.5,226,144},{0,219,146},
                                {.5,214,145},{1,213,144}});
            pilot.bone(top,{215.,108.},4.1,-1.5);
            pilot.bone(top,bend,5.5,2.);
            pilot.knuckle(top,5.4,-25);
            pilot.bone(bend,pilot.wrist,4.9,2.3);
            pilot.knuckle(bend,5.8,41);
            pilot.knob(mix(pilot.wrist,bend,.087),3.9);
        });
        head(c,light,*this);
        pilot.pair([&](bool other){pilot.footAndLeg(other);});
        pilot.pair([&](bool){pilot.hand();});
    }

    void ribs(){
        const double inward=range(g,4.,8.);
        const double gather=range(g,5.,8.);
        double y=track(g,{{0,105},{1,106},{2,112},{3,117},{4,122},{5,124},{6,127},{7,130},{8,136}});
        double end=track(g,{{0,151},{1,151},{2,158},{3,168},{4,174},{5,172},{6,178},{7,166},{8,165}});
        if(g<8.){
            const double high=track(g,{{0,171},{4,174},{5,171},{6,178},{7,166},{8,166}});
            shaft({235.,end-1.},{235.,high+6.},8.2,.3,dim);
            for(int i=0;i<3;++i){
                double v=mix(Point{235,end-4},Point{235,high+3},i/3.).y;
                move(230,v-3);curve(224,v-3,227,v+4,232,v+4);
                curve(242,v+4,245,v+1,242,v-3);close();plane({235,v},9.,dim);
            }
            const double pelvis=track(g,{{0,184},{4,184},{5,181},{6,180},{7,174},{8,168}});
            Layer origin(c);shift(235,pelvis);scale(1.-.1*gather,1.-.55*gather);
            move(-25,-9);curve(-30,-23,-18,-25,-12,-15);
            curve(-7,-11,5,-12,12,-15);curve(23,-26,30,-17,24,-7);
            curve(20,0,22,11,16,12);curve(10,16,8,4,0,4);
            curve(-7,4,-9,15,-16,12);curve(-24,11,-19,0,-25,-9);
            plane({0,-9},23.,dim);
        }
        if(g>=8.) {
            move(206,168);curve(205,161,213,159,219,164);
            curve(224,166,247,166,252,164);curve(263,157,269,165,264,170);
            curve(262,176,256,174,250,171);curve(242,166,230,167,222,171);
            curve(214,175,207,176,206,168);close();plane({235,161},32.);
        }
        {
            Layer origin(c);
            shift(235,y);
            const double spread=track(g,{{0,25},{2,28},{3,29},{4,30},{5,30},{6,33},{7,32},{8,28.8}});
            const double height=end-y;
            if(g<8){
                move(-spread,4);curve(-spread-9,26,-spread*.65,height,0,height);
                curve(spread*.63,height,spread+10,25,spread,4);close();fill(0x17132a,.92);
                for(int j=4;j>=0;--j){
                    double py=height*(.11+j*.191);
                    double w=spread*std::array<double,5>{.94,1.,.99,.95,.78}[j];
                    double rise=range(g,1.,4.)*3.+inward*1.8;
                    for(double sign:{1.,-1.}){
                        Layer side(c);scale(sign,1);
                        move(3,py+3);curve(w*.7,py,w-2,py-4,w-3,py-8-rise);
                        curve(w+1,py-12-rise,w+6,py-4,w-1,py+.3);
                        curve(w*.71,py+4.9,10,py+6.1,3,py+7.5);close();
                        plane({w*.42,py},w*.84,dim,1.03);
                    }
                }
                move(-6,-1);curve(-7,15,-5,height-15,-10,height-7);
                line(-17,height+1);curve(-8,height,-5,height-3,0,height-3);
                curve(8,height-3,10,height,17,height+1);line(10,height-7);
                curve(5,height-15,7,15,6,-1);close();plane({0,20},28.,dim,.39);
            }
            if(g>7.){
                // In extreme foreshortening the cage rolls up around
                // the head. The shoulders continue to swing outside it.
                double u=range(g,7.,8.);
                double height=22.+u*2.5;
                oval(0,1,spread+2,height,0);fillEdge(0x16122b,1.4,pen);
                oval(0,1,spread+2,height,0);stroke(5.*u,pen);
                oval(0,1,spread+2,height,0);stroke(2.75*u,light.flat?ivory:0xd3bba7);
                joint({0.,1.-height},4.1,-2,.89+dim*.07);
            }
        }
    }

    void foot(bool other){
        double reach=range(g,4.,8.);
        double step=std::min(g,10.);
        Layer side(c);
        if(other){shift(470.4,0);scale(-1,1);}
        Point hip=motion(step,{{0,218,185},{4,218,185},{5,217,180},{6,218,178},
                                 {7,215,176},{8,211,168},{10,211,168}});
        Point knee=motion(step,{{0,188,139},{4,188,139},{5,184,139},
                              {6,182,145},{7,174,154},{8,166,155},{9,165,156},{10,165,156}});
        Point heel=motion(step,{{0,206,196},{4,206,196},{6,207,196},{7,205,195},
                                  {8,204,195},{9,204,195},{10,205,196}});
        if(other) {
            hip.y+=1.9*reach;knee.x-=2.7*reach;knee.y-=6.1*reach;
            heel.x-=1.4*reach;heel.y+=1.6*reach;
        }
        if(g>8.){
            hip.x-=range(g,8.,10.)*4.;
            knee.x-=range(g,8.,14.)*2.;
        }
        shaft(hip,knee,7.,1.9,dim);
        shaft(knee,heel,6.3,1.45,dim);
        joint(knee,7.2,34,dim);
        joint(hip,4.9,27,dim);
        for(int i=0;i<4;++i){
            Point a{heel.x+1,heel.y-6.+i*2.25};
            Point jointA{heel.x-19+i*1.8,a.y-1.35};
            double rest=track(g,{{7,1},{8,.79},{9,.87},{10,1}});
            Point z{jointA.x-13+1.1*i-2.2*reach,
                    jointA.y+rest*(12+2*i)+2*reach};
            if(other)z=z+Point{-1.3*reach,-2.7*reach};
            else z.y+=5.6*reach;
            if(g>=8&&g<9&&other)z.y-=2.*(9-g);
            shaft(a,jointA,3.1+.75*reach,.96,dim,.9);
            digit(jointA,mix(jointA,z,.5)+Point{-2,-5},z,1.7+.52*reach,dim,-1.,.51);
        }
        joint(heel+Point{1,-3},6.7,21,dim);
        for(int i=0;i<3;i++)
            joint(heel+Point{3.+i*4.,.24},3.15,i*22.,dim,.89);
    }

    Point shoulder(bool r) const {
        return r?motion(g,{{0,267,85},{1,267,94},{2,266,104},{3,264,112},{4,260,120},
                  {5,267,123},{6,273,124},{7,277,129},{8,281,130},{9,284,130},{10,287,131},
                  {11,293,133},{12,299,133},{13,306,134},{14,317,137},{15,326,139},
                  {16,334,140},{17,346,140},{18,361,134},{19,390,143},{20,417,151},{21,462,154},{22,496,156},{23,531,158},{25,598,184}})
                :motion(g,{{0,203,85},{1,204,94},{2,205,104},{3,207,112},{4,210,120},
                  {5,206,122},{6,201,125},{7,196,127},{8,193,131},{9,191,130},{10,185,131},
                  {11,180,132},{12,174,134},{13,170,133},{14,161,134},{15,141,132},
                  {16,131,135},{17,116,134},{18,106,134},{19,85,142},{20,48,146},{21,15,150},{22,-12,156},{23,-61,158},{25,-141,194}});
    }
    Point elbow(bool r) const {
        return r?motion(g,{{0,251,146},{1,263,144},{2,265.1,148.7},{3,269,158},{4,265,173},
                    {5,280,171},{6,294,165},{7,313,160},{8,325,154},{9,337,158},
                    {10,352,165},{11,366,173},{12,382,178},{13,396,185},{14,411,191},
                    {15,437,196},{16,449,194},{17,513,219},{19,585,218},{22,718,222}})+Point{.8*beat,-3.*beat}
                :motion(g,{{0,219,146},{1,208,145},{2,205.6,155.2},{3,201,164},{4,201,177},
                    {5,186,174},{6,173,168},{7,155,157},{8,143,150},{9,135,151},
                    {10,126,156},{11,114,158},{12,105,160},{13,80,169},{14,65,170},
                    {15,34,187},{16,8,192},{17,-42,218},{19,-102,218},{22,-257,261}})+Point{2.*beat,-4.*beat};
    }
    Point wrist(bool r) const {
        return r?motion(g,{{0,251,193},{1,233,188},{2,214.5,175.4},{3,199,159},{4,194.3,123},
                  {5,205,158},{6,235,187},{7,258,195},{8,300,194},{9,313,212},
                  {10,333,236},{11,372,244},{12,404,265},{13,436,276},{14,518,280},
                  {15,526,271},{16,566,259},{17,694,278}})+Point{3.*beat,-5.*beat}
                :motion(g,{{0,219,193},{1,239,188},{2,257.5,171.2},{3,269,158},{4,273,126},
                  {5,252,154},{6,230,186},{7,210,195},{8,171,194},{9,156,208},
                  {10,132,215},{11,102,228},{12,72,230},{13,28,256},{14,-48,265},
                  {15,-57,268},{16,-95,260},{17,-213,307}})+Point{3.*beat,-1.8*beat};
    }
    void fingers(bool r){
        const auto root=wrist(r);
        const double side=r?-1.:1.;
        const double lag=std::sin((g-std::floor(g))*pi);
        // The hands follow the elbow, crossing at different heights.
        // At full extension the two palms rotate in different directions.
        const Point leftTips[]={{-8,32},{-2,37},{4,37},{10,31}};
        const Point freeL[]={{-15,54},{2,69},{18,53},{30,40}};
        const Point freeR[]={{-39,22},{-25,43},{-8,55},{15,52}};
        for(int i=0;i<4;++i) {
            Point start=root+Point{(i-1.4)*4.5*side,2.};
            Point z=motion(g,{{0,leftTips[i].x,leftTips[i].y},{1,13.+5.*i,40.-3.*i},
                {2,-32.+6.*i,35.-6.*i},{3,6.+4.*i,35.-1.3*i},{4,14.-5.5*i,42.-2.7*i},
                {5,34.-i*2.,16.-i*5.},{6,35.-i*2.,2.-i*4.},{7,34.-i*4.,10.-i*4.},
                {8,10.+9.5*i,38.-i*11.1},{9,14.+9.*i,40.-i*7.5},
                {10,freeL[i].x*.5,freeL[i].y*.72},{11,freeL[i].x,freeL[i].y},
                {12,freeL[i].x*1.33,freeL[i].y*1.17},{13,freeL[i].x*1.63,freeL[i].y*1.22}});
            z.x*=side;
            if(r) {
                if(g<=4.)z.y+=range(g,2.,4.)*(i-1.)*2.2;
                if(g>=7.) {
                    z=mix(z,motion(g,{{7,-31.+i*3.,9.-i*5.},{8,-33.+i*4.,25.-i*6.},
                          {9,-39.+i*9.,17.+i*7.},{10,freeR[i].x*1.1,freeR[i].y*.81},
                          {11,freeR[i].x*1.12,freeR[i].y*1.2},{12,freeR[i].x*1.3,freeR[i].y*1.25},
                          {13,freeR[i].x*1.8,freeR[i].y*1.5}}),range(g,7.,8.));
                    start.x=root.x+(i-1.5)*4.6;
                }
            }
            z.y+=lag*(i==3?1.1:2.1);
            if(g>=3&&g<=5){
                const double rest=window(g,3,4,4,5);
                z.x+=rest*side*(i==3?-7.:0);
                z.y-=rest*beat*3.;
            }
            if(g>=3.&&g<=5.){
                const double hang=window(g,3.,4.,4.,5.);
                double spread=i==0?13.:(i==1?10.:i==2?6.:2.);
                start=mix(start,root+Point{side*spread*.55,6.},hang);
                z=mix(z,Point{side*spread,39.-(i-1)*(i-1)*2.8-4*beat},hang);
            }
            if(g>=9.&&g<=13.){
                double bend=range(g,9.,11.);
                if(!r&&g<11) z.x+=bend*(12.+(i-1)*2.)*window(g,9.,10.,10.,11.);
            }
            Point mid=mix(start,root+z,.48);
            mid.x+=side*track(g,{{0,0},{1,4},{2,0},{3,6},{4,5},{5,-1},{7,0},{8,7},{10,-3},{12,-2}});
            mid.y+=track(g,{{0,0},{1,-1},{2,2},{3,0},{4,1},{5,-2},{6,0},{7,4},{8,-9},{9,-7},{10,-2},{12,-4}});
            if(g>9){
                const double flare=range(g,9.,11.);
                if(!r){
                    mid.x+=flare*std::array<double,4>{-4.5,8.,14.,18.}[i];
                    mid.y-=flare*(i>1?6:1);
                }else{
                    mid.x+=flare*std::array<double,4>{2.,3.,8.,8.}[i];
                    mid.y-=flare*(i==0?13:2);
                }
            }
            double weight=track(g,{{0,1.9},{1,2.2},{3,2.78},{4,2.5},{6,2.37},{7,1.95},
                                  {8,1.74},{9,2.22},{11,1.95},{13,3.3}});
            digit(start,mid,root+z,weight,dim,(i-1.45)*side*1.9,.22+.47*dim);
        }
        joint(root,track(g,{{0,9},{2,6},{4,6},{7,6.3},{8,6.2},{10,7},{13,9}}),
              r?32:-17,dim);
    }
    void upperArm(bool r){
        const auto a=shoulder(r),b=elbow(r);
        const double side=r?1.:-1.;
        double width=track(g,{{0,5.5},{4,6.2},{7,5.6},{8,6.3},{10,8.5},
                      {12,10.3},{14,13.1},{16,17},{18,21},{20,26},{23,42},{26,56}});
        double radius=width*(1.07-.31*range(g,9.,15.));
        Point collar{235.+side*std::min(32.,std::abs(235.-a.x)*.54),a.y+track(g,{{0,25},{2,10},{4,3},{8,9},{12,5},{16,1}})};
        shaft(collar,a,width*.93,side*2.,dim,1.12);
        shaft(a,b,width,side*track(g,{{0,-2},{4,4},{6,-6},{9,-2},{12,-3},{17,-9},{21,-16}}),dim);
        joint(a,radius,r?-8:22,dim);
    }
    void forearm(bool r) {
        Point a=elbow(r),b=wrist(r);
        double side=r?-1.:1.;
        double lit=1.-range(g,0.,1.)*.6-range(g,1.,3.)*.4;
        double size=track(g,{{0,5.1},{1,5.3},{2,7.2},{3,5.9},{4,6.55},{5,5.9},{7,6.7},{8,6.3},{10,8.5},{12,9.2},{13,11.6},{15,16},{17,23}});
        double bend=track(g,{{0,1.8},{1,1.4},{2,-1.1},{3,0},{4,r?4.8:-4.35},{5,-4.1},
                             {6,3.},{7,5.2},{8,6.1},{10,3.4},{11,-.7},{12,3.8},{13,4.2}});
        if(g<17.4){
            if(g>1.&&g<3.){
                double crossing=window(g,1.,2.,2.,3.);
                double down=r?2.8:-.2;
                band(a,mix(a,b,.32)+Point{0.,down*crossing},
                       mix(a,b,.67)+Point{0.,down*.68*crossing},b,
                       size*.61,size*(r?.72:.22),size*.22,size*.49);
                plane(mix(a,b,.5),44.,dim*lit);
            }else if(g>=3&&g<=5){
                double curl=window(g,3,4,4,5);
                double far=r?1.:-1.;
                band(a,mix(a,b,.31)+Point{0,(r?3.4:1.2)*far*curl},
                     mix(a,b,.73)+Point{0,-(r?6.85:-3.9)*far*curl},b,size*.63,size*.27,
                     size*(r?.51:.26),size*.57);
                plane(mix(a,b,.6),54.,dim*lit);
            }else shaft(a,b,size,bend*(g>=7?-side:1.),dim*lit,1.12);
        }
        joint(a,size*(1.02-.085*window(g,1,2,2,3)),r?11:38,dim*lit);
        if(g<15) {
            double knob=track(g,{{0,4},{1,5},{2,5.3},{3,6.},{4,6.7},{5,4.2},{6,5},{7,5.5},
                                 {8,5.4},{10,6.5},{11,8.7},{13,10.4}});
            joint(b+Point{side*.48*range(g,2.,4.)*(1.-range(g,4.,5.)),0},knob,r?19:34,dim*lit);
        }
    }
    void play(){
        if(f<=2330){pilot.perform();return;}
        if(!light.flat&&f<2519)halo({235,202.5},43,3.5,0x4d2846,.78);
        if(f<=2374.){glance();return;}
        if(g<21.5){
            ribs();
            foot(false);foot(true);
        }
        upperArm(false);upperArm(true);
        if(g<17.4){
            if(g<5.8){
                fingers(false);fingers(true);
            }
            // The arm reaching left crosses in front of the other.
            forearm(false);forearm(true);
            if(g>=5.8&&g<15.){
                fingers(true);fingers(false);
            }
        }
        if(f<=2509.)head(c,light,*this);
    }
};
} // namespace flight
