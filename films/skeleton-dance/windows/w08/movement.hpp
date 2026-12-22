#pragma once
#include "curves.hpp"

namespace answer {
// The firm points of the pull are the left wrist, the far muzzle and
// two sets of feet. A change of grip also changes the length in view.
// Each channel below is a motion constraint, never a new exposure.
struct Movement {
    const Pose &from, &to;
    int start, end;
    bool right;
    double progress;

    static Point wrist(double f) {
        return motion(f,{{1861,168,198},{1862,174,189},{1863,210,163},
            {1864,246,153},{1865,277,153},{1866,277,153},{1867,257,157},
            {1868,237,153},{1869,216,148},{1870,195,144},{1874,195,144},
            {1878,244,151},{1882,244,151},{1886,173,128},{1890,173,128},
            {1894,218,143},{1898,218,143},{1902,141,114},{1906,141,114},
            {1910,202,137},{1914,202,137},{1918,95,90},{1922,95,90},
            {1926,159,110},{1930,159,110},{1931,145,104},{1932,113,87},
            {1933,80,75},{1934,59,74},{1935,56,73},{1936,49,71},{1937,52,72}});
    }
    static Point reach(double f){
        return motion(f,{{2017,151,199},{2018,163,188},{2019,176,174},
            {2020,192,135},{2021,180,131},{2023,180,131},{2024,189,133},
            {2025,195,137},{2026,210,141},{2027,221,144},{2028,228,162},
            {2029,226,183},{2053,226,183},{2054,216,185},{2055,208,179},
            {2056,194,171},{2057,174,167},{2058,166,157},{2059,151,141},{2060,140,138}});
    }
    static double zone(Point p,Point centre,double radius){
        double dx=p.x-centre.x,dy=p.y-centre.y;
        return 1.-range(std::hypot(dx,dy),radius*.4,radius);
    }
    Point part(Point p,Material material) const {
        if(progress==0 || &from==&to || !to.key)return p;
        if(right && start>=2092){
            if(material!=Fur)return p;
            Point ray=p-Point{374.,122.};
            const double radius=std::hypot(ray.x,ray.y);
            double front=range(radius,32.,99.);
            // The first outward fingers lift away from the seat. The
            // hand, face and tail only travel with the ring when covered.
            if(start<2097)front*=1.-range(p.y,128.,199.);
            const double travel=10.+15.*range(start,2095.,2101.);
            return p+ray*(front*progress*travel/std::max(radius,26.));
        }
        if(right && end>=2092)return p;
        Point velocity{};
        if(from.eye.x && to.eye.x)velocity=to.eye-from.eye;
        // The face turns as a unit. Do not let the near and far lids
        // acquire different velocities when the paw crosses the temple.
        const double face=1.-range(std::hypot(p.x-from.eye.x,p.y-from.eye.y),30.,58.);
        if(material!=Fur)return p+velocity*progress;
        const double body=right?range(p.x,294,365):1.-range(p.x,104,174);
        Point move=velocity*(.54-.30*body);
        move=mix(move,velocity,face);
        if(!right && start>=1861 && start<=1966 && end<=1966){
            const Point palm=wrist(from.key),next=wrist(to.key);
            const double hold=zone(p,palm,40);
            move=mix(move,next-palm,hold*(1.-zone(p,from.eye,20)));
        }
        // The released tip accelerates before the elbow comes down.
        if(right && start>=1967 && start<1972 && end>=1967 && end<1973){
            auto tip=[](int f){return motion(f,{{1967,76,78},{1968,104,92},
                {1969,137,103},{1970,172,114},{1971,214,130},{1972,254,146}});};
            move=mix(move,tip(end)-tip(start),zone(p,tip(start),65));
        }
        if(!right && start>=2017 && end>=2017 && start<=2060 && end<=2060){
            const Point hand=reach(start);
            move=mix(move,reach(end)-hand,zone(p,hand,46)*(1.-zone(p,from.eye,26)));
        }
        if(right && start>=1934 && end<=1966 && start<=1966 && end>=1934){
            // The near paw travels down as the far one folds under the jaw.
            const Point near[4]={{234,184},{242,191},{256,194},{265,188}};
            const Point far[4]={{267,184},{253,176},{244,167},{239,175}};
            auto i=(start-1934)%4,j=(end-1934)%4;
            const double a=zone(p,near[i],26), b=zone(p,far[i],26);
            move=mix(move,near[j]-near[i],a);
            move=mix(move,far[j]-far[i],b*(1-a));
            if(std::abs(p.y-198.)<3. && p.x>217 && p.x<284)
                move=move*(1.-range(p.y,195.,198.));
        }
        // Weight stays on the stone. A paw lifted clear of it is free.
        const double cap=right?range(p.x,285.,325.)*(1.-range(p.x,379.,400.)):
            range(p.x,54.,79.)*(1.-range(p.x,147.,170.));
        move=move*(1.-range(p.y,173,198)*cap);
        // The tail follows the rump with a little delay at the free end.
        const double free=right?range(p.x,384,432):1.-range(p.x,32,75);
        move=move*(1.-free*.46);
        // Give the cheek priority over hand motion, then bind the two
        // edges of the exposed bridge even as it shortens near the eye.
        move=mix(move,velocity,face);
        if(from.split){
            const double spool=std::hypot(p.x-from.join.x,p.y-from.join.y);
            const Point pull=to.split?to.join-from.join:Point{};
            move=mix(move,pull,1.-range(spool,6.5,21.));
        }
        // The tail falls behind the four-foot landing. Keep the heel
        // anchored while the free section follows the arc over the rail.
        if(right && start>=1979 && end>=1979 && start<=1982 && end<=1982){
            auto arc=[](int n){
                return motion(n,{{1979,472,90},{1980,457,126},
                                 {1981,454,146},{1982,443,175}});
            };
            const double lever=range(p.x,371.,436.);
            const Point travel=arc(end)-arc(start);
            move=mix(move,{travel.x*.83,travel.y},lever);
        }
        if(std::hypot(move.x,move.y)<.36)return p;
        return p+move*progress;
    }
};

struct Action {
    const Drawings& drawings;
    int f;
    double phase;
    Movement at(bool right) const {
        // A topology change has just one visible contour, even between
        // steps. Carry the nearer drawing towards the same physical event.
        bool back=phase>.5 && drawings.actor(f+1,right).key;
        if(!right && (f==1853 || f==2024 || f==2075 || f==2076))back=false;
        if(right && (f==1981 || f==2091 || f==2099 || f==2100 || f==2101))back=false;
        const int a=f+int(back),b=f+int(!back);
        const double q=(!right && f==1853)?0.:(back?1.-phase:phase);
        const double u=q*(.79+.21*q*(3.-2.*q));
        return {drawings.actor(a,right),drawings.actor(b,right),a,b,right,u};
    }
};
} // namespace answer
