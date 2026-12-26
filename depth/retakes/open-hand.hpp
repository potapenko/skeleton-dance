#pragma once
#include "../../films/skeleton-dance/windows/w28/gesture.hpp"

namespace playphraseme::w28 {
// During the release the two raised hands pass behind the falling
// legs. At the right a stone enters the same light as two fingertips.
// Follow each pen line through the crossing, independently of its value.
struct OpenHands {
    using Arc=std::array<Point,4>;
    const Gesture& turn;
    int key;
    Pose layer{};
    explicit OpenHands(const Gesture& action):turn(action),key(action.pose().key){}
    static bool fragment(int pose,Material kind,const Contour& path){
        if(kind!=player && kind!=partner)return false;
        double l=488,r=0,t=360,b=0;
        for(auto p:path){
            l=std::min(l,p.x);r=std::max(r,p.x);t=std::min(t,p.y);b=std::max(b,p.y);
        }
        if(pose<=7090){
            // The left tips were split between the two players as
            // the leg crossed. Keep the actual foot in front of them.
            return (kind==player && l>280 && b<47) ||
                   (l>154 && r<198 && b<23);
        }
        // The upper right finger is continuous with the moving palm.
        return kind==player && ((l>273 && b<43) || (l>114 && r<161 && b<33));
    }
    static Point axis(const Arc& p,double t){
        double u=1.-t;
        return p[0]*(u*u*u)+p[1]*(3*u*u*t)+p[2]*(3*u*t*t)+p[3]*(t*t*t);
    }
    template<class Place>
    void digit(Arc arc,double radius,Place place){
        // Work along the finger. Its inner edge narrows towards the
        // root. Keep the small cap on the free end as the hand turns.
        for(auto& p:arc)p=place(p);
        Contour one,two;
        Point direction{};
        for(int j=0;j<=9;++j){
            double t=j/9.,u=1.-t;
            auto p=axis(arc,t);
            Point line=(arc[1]-arc[0])*(u*u)+(arc[2]-arc[1])*(2*t*u)+(arc[3]-arc[2])*(t*t);
            direction=line*(1./std::max(.01,std::sqrt(norm2(line))));
            Point edge=Point{-direction.y,direction.x}*(radius*(.63+.48*ease(t)-.38*range(t,.78,1.)));
            one.push_back(p+edge);
            two.push_back(p-edge);
        }
        one.push_back(arc[3]+direction*(.72*radius));
        one.insert(one.end(),two.rbegin(),two.rend());
        layer.paths[player].push_back(std::move(one));
    }
    void rise(){
        // The open hand is almost stationary behind the turning leg
        // on the first three photographs. The right wrist springs up
        // and left on the last half-step. The lower end stays behind
        // the thigh until the elbow comes back into view.
        auto wrist=turn.move({287,52},player);
        double lift=unit((52.-wrist.y)/8.);
        double registerY=key==7088?.55:key==7090?-.72:0.;
        auto right=[&](Point p){return turn.move(p+Point{0.,registerY},player);};
        digit({{{283.2,48.1},{283.9,36.8},{287.7,23.8},{291.7,14.1}}},.99,right);
        digit({{{286.9,47.8},{288.5,37.5},{296.5,22.6},{303.1,12.8}}},1.11,right);
        digit({{{290.2,48.7},{294.4,39.4},{305.1,28.2},{313.8,21.1}}},1.10,right);
        digit({{{294.,51.2},{298.1,47.5},{307.9,40.6},{313.9,37.8}}},1.08,right);
        // The hand holds above the wrist while the low shaft is
        // alternately hidden and exposed by the tumbling body.
        Point joint=wrist+Point{-.6,6.};
        Point base={281.-15.*lift,80.+3.*lift};
        auto same=[](Point p){return p;};
        digit({{joint,joint+Point{-.5,6.},base+Point{2.,-6.},base}},3.12,same);

        // The other palm is behind the heel. Follow the turn to its
        // own wrist and retain the cropped end on the first spread.
        Point anchor={146.-15.*lift,21.-lift};
        auto left=[&](Point p){
            auto d=p-Point{146,21};
            return anchor+Point{d.x-.11*lift*d.y,d.y+.12*lift*d.x};
        };
        digit({{{147.,17.},{156.,12.},{166.,3.},{175.,-1.1}}},1.08,left);
        digit({{{149.,19.},{161.,12.},{178.,4.},{194.,.6}}},1.15,left);
        digit({{{150.,21.},{164.,17.},{182.,8.},{194.6,6.}}},1.23,left);
        digit({{{150.,24.},{164.,21.},{181.,20.},{195.,20.4}}},1.18,left);
        auto& palm=layer.paths[player].emplace_back();
        for(auto p:Contour{{138.,26.},{141.,28.},{147.,26.},{151.,23.},{150.,19.},
                            {146.,17.},{141.,18.},{138.,21.}})palm.push_back(left(p));
        if(key==7089){
            // The ankle is clear of the elbow before it uncovers
            // the forearm. Carry that shaft behind the toe.
            Point elbow=turn.move({91.,66.},player);
            Point shaft=turn.move({111.,52.},player);
            digit({{elbow,elbow+Point{3.,-5.},shaft+Point{-7.,5.},shaft}},3.06,same);
        }
        if(lift>.2){
            auto elbowSide=turn.move({136.,31.},player);
            digit({{elbowSide,elbowSide+Point{.3,-2.},anchor+Point{-2.,4.},anchor}},2.45,same);
            auto back=turn.move({211.,83.},player);
            digit({{back,back+Point{15.,-2.},base+Point{-13.,-1.},base}},3.65,same);
        }
    }
    void turned(){
        auto follow=[&](Point p){
            return turn.move(p+Point{0,key==7091?-.42:.12},player);
        };
        digit({{{268.,32.3},{281.,30.6},{293.,28.1},{302.9,27.7}}},1.01,follow);
        digit({{{270.,35.5},{278.,35.8},{297.4,35.3},{307.,35.3}}},.96,follow);
        digit({{{270.,39.},{277.,38.8},{290.4,40.3},{296.3,40.2}}},1.10,follow);
        digit({{{111.,14.8},{120.5,10.5},{139.5,4.2},{148.2,1.85}}},1.29,follow);
        digit({{{117.,17.3},{127.,14.3},{149.,11.1},{159.,10.9}}},1.43,follow);
        digit({{{118.,20.6},{130.,20.7},{150.,21.3},{156.,19.7}}},1.37,follow);
        digit({{{116.2,24.2},{125.,26.8},{140.,29.7},{146.2,30.4}}},1.55,follow);
        if(key==7092 && follow({261.,36.}).x<253.){
            // The leg finally passes below the arm. The uncovered
            // shaft joins the rising elbow behind the departing toes.
            auto same=[](Point p){return p;};
            Point shoulder=follow({193.,78.}),end=follow({262.,58.});
            Point elbow=end+Point{1.8,14.5};
            digit({{shoulder,shoulder+Point{18.,-3.},elbow+Point{-14.,1.},elbow}},3.8,same);
            digit({{elbow,elbow+Point{.8,-4.},end+Point{1.,4.},end}},3.8,same);
        }
    }
    void trace(cairo_t* c){
        if(key<7091)rise();
        else turned();
        drawPaths(c,Gesture(layer,layer,0.),player);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
    }
};
} // namespace playphraseme::w28
