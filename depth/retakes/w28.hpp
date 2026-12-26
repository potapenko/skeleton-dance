#pragma once
#include "cropped-path.hpp"
#include "open-hand.hpp"
#include "../../films/skeleton-dance/windows/w28/dawn.hpp"

namespace playphraseme::w28 {
// The held drawing 7082 returns through 7085. Its head clears the
// frame before the ribs. The chord on the cut is not part of the
// outline. When both temples have returned, follow their measured
// tangents around the arch seen in the complete drawing at 7086.
inline bool returningCrown(const Gesture& action,const Contour& ring,Contour& path){
    const auto count=ring.size();
    if(count<4)return false;
    for(size_t i=0;i<count;++i){
        auto j=(i+1)%count;
        if(ring[i].y>.38 || ring[j].y>.38 || ring[i].x-ring[j].x<20.)continue;
        auto at=[&](size_t k){return action.move(ring[k%count],partner);};
        Point a=at(i),b=at(j);
        if(std::min(a.y,b.y)<.5)return false;
        // The two sides have unequal slopes. The corresponding
        // span on the next drawing rises about five camera units.
        auto tangent=[](Point p){return p*(1./std::max(.01,std::sqrt(norm2(p))));};
        double handle=.36*std::sqrt(norm2(a-b));
        Point l=a+tangent(a-at(i+count-1))*handle;
        Point r=b+tangent(b-at(j+1))*handle;
        path.push_back(a);
        for(int k=1;k<6;++k){
            double t=k/6.,u=1.-t;
            path.push_back(a*(u*u*u)+l*(3.*u*u*t)+r*(3.*u*t*t)+b*(t*t*t));
        }
        for(size_t k=1;k<count;++k)path.push_back(at(i+k));
        return true;
    }
    return false;
}

inline void firstWing(cairo_t* c,const Gesture& action,Material kind){
    using Frame=relief::CroppedPath;
    const auto& paper=action.pose();
    Pose projected{};
    for(const auto& ring:paper.paths[kind]){
        Frame frame;
        if(kind==body || kind==feet){
            frame.observe(ring,Frame::Left,.38,3.,34.);
            if(paper.key<=7126)frame.observe(ring,Frame::Bottom,.38,2.,27.);
        }
        // The bright notch next to the comb on 7134 is inside its
        // small upper lobe. Its detached dark rim is part of the
        // same outline. The twig behind the rising bill belongs
        // to the stationary distant hedge.
        auto inside=[&](double l,double t,double r,double b){
            return std::all_of(ring.begin(),ring.end(),[&](Point p){
                return l<=p.x && p.x<=r && t<=p.y && p.y<=b;
            });
        };
        if(kind==body && ((paper.key==7134 && inside(154,50,164,58)) ||
                          (paper.key==7125 && inside(112,235,121,243)) ||
                          (paper.key==7126 && inside(105,231,121,254))))continue;
        auto& shape=projected.paths[kind].emplace_back();
        for(Point p:ring){
            if(paper.key==7134 && kind==comb && p.x>152. && p.y>63. && p.y<64.){
                for(auto q:Contour{{155.4,60.9},{161.5,56.1},{162.1,54.4},
                                    {161.2,53.1},{159.5,52.6},{157.9,53.6},{155.6,57.7}})
                    shape.push_back(action.move(q,kind));
                continue;
            }
            shape.push_back(frame.expose(p,action.move(p,kind)));
        }
    }
    drawPaths(c,Gesture(projected,projected,0.),kind);
}

// The leg passes in front of the upper eye. The darker part of the
// socket must stay with the cheek when the overlying stroke recedes.
inline void underFoot(cairo_t* c,const Gesture& action,bool lit,const Pose& front,
                      Point offset,bool clear){
    auto ink=[&](const Contour& edge){
        Pose back{};
        back.paths[sockets].push_back(edge);
        drawPaths(c,Gesture(back,back,0.),sockets);
        Brush(c).fill(lit?0x100d25:0x161616);
    };
    auto hollow=[&](const Contour& outline){
        Contour pocket;
        for(Point p:outline)pocket.push_back(action.move(p,player));
        ink(pocket);
    };
    if(action.pose().key==7091){
        // The shin covers the lower edges of both sockets. The
        // sliver between its upper contour and the far brow is ink.
        hollow({{180.,56.},{190.,55.5},{199.8,55.},{200.2,62.},
                {199.6,66.4},{194.2,64.9},{184.4,61.6},{180.,60.5}});
        return;
    }
    hollow({{187.,69.},{194.,69.},{201.,71.},{205.,74.},{207.,78.},
            {207.,83.},{204.,84.},{199.,84.5},{193.,85.},{188.,80.}});
    // This second hollow sits below the slant of the moving ankle.
    // Its low edge turns twice over the two visible high teeth.
    hollow({{203.,82.},{208.5,74.2},{211.1,74.8},{214.2,77.3},
            {217.,76.5},{224.1,79.8},{223.3,82.6},{217.,88.7},
            {213.,91.},{208.1,89.6},{203.3,90.3},{200.8,87.7}});
    if(clear){
        Contour shade;
        for(Point p:front.paths[sockets].at(26))shade.push_back(p+offset);
        ink(shade);
    }
}

// During the last high lift the sheet ends across the raised pelvis
// and the upper ribs. The freed hand then turns behind the moving leg.
template<class Paint>
inline void lifted(cairo_t* c,const Gesture& action,Material kind,bool behind,bool lit,
                   const Book& book,Paint enamel){
    const Pose& paper=action.pose();
    if(paper.key>=7120 && paper.key<=7139 && (kind==body || kind==feet ||
                                              (paper.key==7134 && kind==comb))){
        firstWing(c,action,kind);
        return;
    }
    if(paper.key==7087 && (kind==partner || kind==hollows)){
        // The raised fingers still share an outline with the lifted
        // body here. Their tips hold as the ribs begin their descent.
        Pose layer{};
        for(const auto& ring:paper.paths[kind]){
            auto& line=layer.paths[kind].emplace_back();
            for(Point p:ring){
                double free=range(p.x,267.,282.)*(1.-range(p.y,41.,62.));
                line.push_back(mix(action.move(p,kind),p,free));
            }
        }
        drawPaths(c,Gesture(layer,layer,0.),kind);
        return;
    }
    if(paper.key>=7088 && paper.key<=7092){
        // On the last swing the upper edge of the head was measured
        // on the same loop as the partner's leg. When the right hand
        // turns away the leg reveals the head. Use the complete arc
        // from 7092 at the present head position, behind both feet.
        const auto head=paper.lead.at(6).p;
        const auto centre=action.move(head,player);
        const bool clear=paper.key==7090 && centre.y<head.y-4.;
        if(behind){
            const auto& front=book[7092];
            Point offset=centre-front.lead.at(6).p;
            if(paper.key==7090 || paper.key==7091)underFoot(c,action,lit,front,offset,clear);
            if(clear){
                Pose cranium{};
                auto& cover=cranium.paths[player].emplace_back();
                for(Point p:front.paths[player].at(27))cover.push_back(p+offset);
                drawPaths(c,Gesture(cranium,cranium,0.),player);
                enamel(action);
            }
            OpenHands(action).trace(c);
            enamel(action);
        }
        if(kind==player || kind==partner){
            Pose pose{};
            for(const auto& ring:paper.paths[kind]){
                if(OpenHands::fragment(paper.key,kind,ring))continue;
                auto& path=pose.paths[kind].emplace_back();
                // The short wrist joint follows the palm as it
                // leaves the crossing ankle.
                const bool wrist=paper.key==7090 && kind==player &&
                    std::all_of(ring.begin(),ring.end(),[](Point p){
                        return p.x>275. && p.x<279. && p.y>57. && p.y<61.;
                    });
                // The pale bridge belongs to the lifting skull. On
                // 7090 it touches the near leg without travelling with it.
                const bool bridge=paper.key==7090 && kind==partner &&
                    &ring==&paper.paths[partner].at(29);
                const bool shared=clear && kind==partner && &ring==&paper.paths[partner].at(35);
                const bool shin=paper.key==7090 && kind==player &&
                    (&ring==&paper.paths[player].at(23) || &ring==&paper.paths[player].at(19));
                for(size_t j=0;j<ring.size();++j){
                    // Only the crest between these pen junctions
                    // switches layers. Keep the shaft continuous.
                    if(shared && j>=163 && j<=187)continue;
                    Point p=ring[j];
                    Point q=action.move(p,bridge?player:shin?partner:kind);
                    if(wrist)q.x+=5.35*unit((p.y-q.y)/7.);
                    path.push_back(q);
                }
            }
            drawPaths(c,Gesture(pose,pose,0.),kind);
            return;
        }
    }
    if((paper.key!=7082 && paper.key!=7086) ||
       (kind!=partner && kind!=hollows && kind!=player && kind!=sockets)){
        drawPaths(c,action,kind);
        return;
    }
    Pose projected{};
    for(const auto& ring:paper.paths[kind]){
        relief::CroppedPath frame;
        frame.observe(ring,relief::CroppedPath::Top,.38,2.,11.);
        auto& shape=projected.paths[kind].emplace_back();
        if(kind==partner && paper.key==7082 && returningCrown(action,ring,shape))continue;
        for(Point p:ring)shape.push_back(frame.expose(p,action.move(p,kind)));
    }
    // Use the original pen and side tangents on the projected knots.
    drawPaths(c,Gesture(projected,projected,0.),kind);
}
} // namespace playphraseme::w28
#define drawPaths(context,movement,material) \
    lifted(context,movement,material,((material)==hollows && view!=partnerOnly) || \
           ((material)==sockets && view==leadOnly),view==print,book, \
           [&](const Gesture& g){enamel(g,player);})
#include "../../films/skeleton-dance/windows/w28/program.hpp"
#undef drawPaths
