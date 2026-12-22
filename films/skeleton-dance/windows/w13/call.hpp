#pragma once
#include "light.hpp"

namespace call_and_hide {
inline int profile(int n) {
    // The second call has its own four preparatory turns, all on twos.
    if(n>=3197 && n<3205)return 3197+2*((n-3197)/2);
    const int j=(n-(n>=3205 ? 3205:3013))%32;
    if(j<5)return 3013;
    if(j<8)return 3013+j;
    if(j<26)return 3021+2*((j-8)/2%2);
    return 3020-(j-26)/2;
}

struct Call : Pen {
    const Bird& from;
    const Bird& to;
    double u, opening, reach;
    bool flat;
    static constexpr Color ink=0x090820;
    static double gap(int key) {
        if(key==3013 || key>=3197)return 0;
        return key==3018?.47:key==3019?.72:1.;
    }
    Call(cairo_t* c,const Survey& survey,const Cue& cue,bool pencil)
        :Pen(c),from(survey.owls.at(profile(cue.drawing))),
         to(survey.owls.at(profile(cue.held?cue.drawing:cue.drawing+1))),
         u(&from==&to?0:cue.phase()),
         opening(lerp(gap(profile(cue.drawing)),gap(profile(cue.held?cue.drawing:cue.drawing+1)),u)),
         reach(track(cue.pose(),{{3246,0},{3247,-2.02},{3248,-2.02},{3249,0}})),
         flat(pencil) {}

    template<size_t N>
    std::array<Point,N> between(const std::array<Point,N>& a,const std::array<Point,N>& d) {
        std::array<Point,N> out;
        for(size_t j=0;j<N;++j)out[j]=mix(a[j],d[j],u);
        return out;
    }
    Line along(int part) {
        const Line &a=from.edge[part], &d=to.edge[part];
        Line out;
        for(size_t j=0;j<a.size();++j) {
            auto p=mix(a[j],d[j],u);
            // A free feather end trails its root. The shoulder, crown
            // and seat remain on their own channels. Zero on all keys.
            if(u && (part==0||part==2) && j>1 && j+2<a.size()) {
                const double sign=part==0?-1:1;
                const double relief=unit(sign*(p.x-(a[j-2].x+a[j+2].x)*.5)*.6);
                const double flex=range(p.y,181,210)*(1-range(p.y,249,269));
                p.x-=std::clamp(d[j].x-a[j].x,-15.,15.)*u*(1-u)*.11*flex*relief;
            }
            // In the last raised pair the flank leans with the face,
            // including its lowest return. Only the narrow seat stays
            // locked. The underside of the fan follows by a smaller amount.
            if(part!=3) {
                const double follow=1.-range(p.y,258.,273.);
                p.x+=reach*follow;
                p.y-=.46*reach*follow;
            } else p.x+=.51*reach*range(p.y,298.,309.);
            if(part==3)p.y-=(d[j].y-a[j].y)*u*(1-u)*.09*range(p.y,304,328);
            out.push_back(p);
        }
        // Retain the measured serrations. Subdivision points along one
        // straight fit are redundant only while the local tangent agrees.
        // Ease the faceted tangents on the intervening round spans.
        Line smooth=out;
        for(size_t j=1;j+1<out.size();++j) {
            Point p=out[j];
            const double radius=part==3 ? 1.6 : part==1 ? 2.5 : 3.2;
            auto side=[&](int sign) {
                Point last=p;
                for(int i=int(j)+sign;i>=0 && i<int(out.size());i+=sign) {
                    auto diff=out[i]-p;
                    auto len=std::hypot(diff.x,diff.y);
                    if(len>=radius)return diff*(radius/len);
                    last=out[i];
                }
                return last-p;
            };
            auto l=side(-1),r=side(1);
            const double d=-l.x*r.x-l.y*r.y;
            double factor=range(d/(radius*radius),.21,.94);
            smooth[j]=p+(l+r)*(.18*factor);
        }
        return smooth;
    }
    void trace(const Line& v) {
        auto tangent=[&](size_t i) {
            if(i==0 || i+1==v.size())return Point{0,0};
            Point p=v[i]-v[i-1],q=v[i+1]-v[i];
            if(p.x*q.x+p.y*q.y<=.05)return Point{0,0};
            return (p+q)*(1./6.);
        };
        Point start=tangent(0);
        for(size_t j=1;j<v.size();++j){
            auto end=tangent(j);
            b(v[j-1]+start,v[j]-end,v[j]);
            start=end;
        }
    }
    void shape() {
        auto left=along(0),top=along(1),right=along(2);
        m(left.front());
        trace(left);trace(top);trace(right);
        l({right.back().x-3,280});
        l({left.front().x+4,282});
        close();
        auto tail=along(3);
        m({tail.front().x-1.5,293});
        l(tail.front());trace(tail);
        l({tail.back().x+1,293});
        close();
    }
    void skin(double top,double lean) {
        if(flat){shape();fill(0x111111);return;}
        Layer keep(c);
        cairo_rectangle(c,168,117,158,226);
        clip();
        shape();cairo_clip_preserve(c);
        Light::plumage(c,top,lean);
        // Back light only meets the outer flanks. The lower edge of the
        // torso meets wood, so no bright seam may span the contact.
        cairo_new_path(c);
        for(int index:{0,1,2}) {
            auto path=along(index);
            m(path.front());
            trace(path);
        }
        Gradient rim(0,135,0,270);
        rim.at(0,0xffc782,.58);rim.at(.45,0xbb8a94,.32);rim.at(1,0x75618b,0);
        lineWash(rim,1.55);
    }
    void aperture(int side) {
        if(side==0) {
            // The narrow projecting eye hugs the bill on the turn.
            auto q=between(from.far,to.far);
            m(q[0]);
            b({q[0].x+.1,q[0].y-6},q[1]+Point{-5.5,3},q[1]);
            b(q[1]+Point{2,1},q[2]+Point{.8,-2.3},q[2]);
            b(q[2]+Point{-.5,4},q[3]+Point{1,-1},q[3]);
            b(q[3]+Point{-2,1},q[0]+Point{.6,1.7},q[0]);
        } else {
            auto q=between(from.near,to.near);
            m(q[0]);
            b(q[0]+Point{-.2,-5},q[1]+Point{-2,3},q[1]);
            b(mix(q[1],q[2],.24)+Point{0,-.4},mix(q[1],q[2],.81)+Point{-1,-1},q[2]);
            b(q[2]+Point{3,1},q[3]+Point{.5,-6},q[3]);
            b(q[3]+Point{-.9,8},q[4]+Point{7,.3},q[4]);
            b(q[4]+Point{-5,0},q[0]+Point{.6,5},q[0]);
        }
        close();
    }
    void eye(int side) {
        auto a=from.pupils[side],d=to.pupils[side];
        auto centre=mix(a.centre,d.centre,u);
        Layer keep(c);
        aperture(side);
        color(flat?0x161616:ink);
        cairo_set_line_width(c,2.65);
        cairo_stroke_preserve(c);
        clip();
        if(flat)paint(0xe2e2e2);
        else {
            Gradient honey(centre.x,centre.y-14,centre.x+2,centre.y+16);
            honey.at(0,0xffefb6);honey.at(.57,0xffdf9b);honey.at(1,0xe5b982);
            paint(honey);
        }
        oval(centre.x,centre.y,lerp(a.width,d.width,u),lerp(a.height,d.height,u),
             lerp(a.angle,d.angle,u));
        fill(flat?0x121212:ink);
    }
    void beak() {
        auto q=between(from.bill,to.bill);
        auto root=q[0],point=q[2],inside=q[3],base=q[4],lower=q[5],outside=q[6];
        if(opening>0) {
            // The inner edge of the projecting lower lip returns at
            // the inside corner. It never becomes a separate smile.
            Point mid=mix(inside,lower,.58)+Point{-1.4*opening,0};
            m(inside);b(mix(inside,base,.68)+Point{0,-4*opening},base,lower);
            b(mid+Point{0,1.5*opening},inside+Point{0,1},inside);
            fill(flat?0x171717:ink);
            m(inside);b(mix(inside,mid,.22),mid,lower);
            stroke(.92,flat?0x8a8a8a:0xd49058,.92*opening);
        }
        m(root);
        b(mix(root,q[1],.65),q[1]+Point{-.2,-1.7},point);
        b(point+Point{1.3,-1.8},inside+Point{-1.8,0},inside);
        b(mix(inside,base,.56)+Point{.8,-4.8*opening},base+Point{.3,-3.1*opening},base);
        b(mix(base,lower,.28),lower+Point{1,-2*opening},lower);
        b(lower+Point{-.4,2.7*opening},outside+Point{-1,1.6*opening},outside);
        b(outside+Point{1.35+opening,-2-3.1*opening},q[7]+Point{2*opening,0},root);
        close();
        Gradient light(root.x-2,root.y,root.x+1,outside.y+.1);
        light.at(0,0xffecaf);light.at(.57,0xf9c77b);light.at(1,0xe19350);
        if(flat)fillEdge(0xd5d5d5,.99,0x101010);else fillEdge(light,.99,ink);
    }
    void draw() {
        auto peak=mix(from.edge[1].front(),to.edge[1].front(),u);
        skin(peak.y-.46*reach,peak.x+reach-224);
        shift(reach,-.46*reach);
        eye(0);eye(1);beak();
    }
};
} // namespace call_and_hide

