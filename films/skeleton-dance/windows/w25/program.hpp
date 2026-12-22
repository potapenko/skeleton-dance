#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "poses.hpp"
#include "guide.hpp"
#include "light.hpp"

namespace fiddle {
struct View {
    bool set=true,player=true,cat=true,bow=true,lit=true;
    bool visible(Cast who)const {
        return who==Cast::player?player:who==Cast::cat?cat:bow;
    }
};

// In the two short snaps the palm turns over in one exposure. Carry
// the wrist around the knuckles. The forearm bends to follow, while
// the bow has its own arc. A linear wrist chord would erase the hand.
inline Part turn(int id,const Cel& a,const Cel& b,const Cel& c,const Cel& d,double u){
    Part hand=animate(760,a,b,c,d,u);
    const auto& from=b.parts.at(760).v;
    const auto& to=c.parts.at(760).v;
    Point pivot=hand.v.back();
    auto angle=[](Point p){return std::atan2(p.y,p.x);};
    double by=std::remainder(angle(to.back()-to.front())-
                             angle(from.back()-from.front()),2*pi);
    auto rotate=[](Point p,double v){return p*std::cos(v)+right(p)*std::sin(v);};
    auto carry=[&](Point l,Point r){
        return pivot+mix(rotate(l-from.back(),u*by),rotate(r-to.back(),(u-1)*by),u);
    };
    auto p=animate(id,a,b,c,d,u);
    if(id==751){
        Point travel=carry(from.front(),to.front())-p.v.back();
        p.v[2]=p.v[2]+travel*.73;
        p.v[3]=p.v[3]+travel;
    }else{
        auto& l=b.parts.at(id).v;
        auto& r=c.parts.at(id).v;
        for(size_t j=0;j<p.v.size();++j)p.v[j]=carry(l[j],r[j]);
    }
    return p;
}

// Topological switches are discrete, but the outgoing detail still
// rides its parent right up to the following exposure. Interpolating
// by shape number alone would carry teeth onto the turning cheek.
inline Part perform(int id,const Cel& a,const Cel& b,const Cel& c,const Cel& d,
                    int i,int j,double u){
    auto attached=[&](Point delta){
        Part piece=b.parts.at(id);
        for(auto& p:piece.v)p=p+delta*u;
        return piece;
    };
    if(i!=j&&u>0){
        if(id==764&&i==6399&&j==6394){
            auto flick=b.parts.at(id);
            auto finger=turn(761,a,b,c,d,u);
            Point base=flick.v.front();
            for(auto& v:flick.v){
                Point lengthwise=v-base;
                v=finger.v.front()+(lengthwise*std::cos(-1.29*u)+
                                     right(lengthwise)*std::sin(-1.29*u))*(1-u*.72);
            }
            return flick;
        }
        if((id==751||(id>=760&&id<=763))&&i>=6316){
            auto& x=b.parts.at(760).v;auto& y=c.parts.at(760).v;
            Point h=x.back()-x.front(),k=y.back()-y.front();
            if(h.x*k.x+h.y*k.y<.76*length(h)*length(k))return turn(id,a,b,c,d,u);
        }
        if((i==6295||i==6296)&&id>=620&&id<630)
            return attached(pull(j).grip-pull(i).grip);
        if(i==6299&&id>=620&&id<640)
            return animate(id,a,b,c,c,u);
        if((i==6300||i==6314)&&id>=620&&id<640)
            return attached(pull(j).grip-pull(i).grip);
        if(i==6300&&id>=400&&id<430)
            return attached(look(j).temple-look(i).temple);
        if(i==6277&&j==6294){
            if(id==703)return attached(shape(j).end-shape(i).end);
            if(id>=213&&id<230)return attached(braced(j).face-braced(i).face);
            if(id>=620&&id<640)return attached(pull(j).grip-pull(i).grip);
        }
        if(i==6298){
            if(id>=121&&id<=128)return attached(braced(j).backL-braced(i).backL);
            if(id>=134&&id<=136)return attached(braced(j).frontL-braced(i).frontL);
            if(id>=138&&id<=141)return attached(braced(j).frontR-braced(i).frontR);
        }
        if(i==6299&&id>=210&&id<230)return attached(braced(j).face-braced(i).face);
        if(i==6300){
            if(id>=144&&id<160)return attached({-28,-1});
            if(id>=134&&id<=136)return attached({-54,3});
            if(id>=137&&id<=139)return attached({-27,9});
            if(id==130||id==131){
                auto arm=b.parts.at(id);
                Point shift=id==130?Point{-54,4}:Point{-27,9};
                for(size_t h=0;h<4;++h)
                    arm.v[h]=arm.v[h]+mix(Point{-28,0},shift,h/3.)*u;
                return arm;
            }
            if(id==100||id==101)return attached({9,-22});
        }
        if(i==6315&&id>=761&&id<770)return attached(reach(j).knuckles-reach(i).knuckles);
        if(i>=6316&&id==764&&c.parts.find(id)==c.parts.end())
            return attached(reach(j).knuckles-reach(i).knuckles);
        if(j==6314&&id>=118&&id<122)return attached({0,7});
        if(i==6303&&j==6304&&id>=171&&id<=173)return attached({2,-11});
        if(i==6309&&j==6303&&id>=181&&id<=184){
            auto tooth=attached({0,0});
            double base=id<=182?279+16*u:319;
            for(auto& v:tooth.v)
                v.y=base+(v.y-(id<=182?279.:319.))*(1-u*.9);
            return tooth;
        }
        if(i==6302&&j==6314&&id>=190&&id<=191){
            auto tip=attached({0,0});
            for(auto& v:tip.v)v.y=318+(v.y-318)*(1-u);
            return tip;
        }
        if((i==6325||i==6342)&&id>=620&&id<630)
            return attached(pull(j).grip-pull(i).grip);
    }
    return animate(id,a,b,c,d,u);
}
class Player {
    procession::Stage stage;
    Sheet page;
    Guide guide;
    std::map<int,Cel> drawings;
    const Cel& at(int drawing){
        int n=key(std::clamp(drawing,6277,6516));
        // The third pull uses the first gesture, but the photographed
        // temple and both sockets sit lower. Keep that return distinct.
        int pageId=drawing==6285?drawing:n;
        auto it=drawings.find(pageId);
        if(it==drawings.end()){
            it=drawings.emplace(pageId,pose(n)).first;
            guide.correct(it->second,n);
            if(pageId==6285)
                for(auto& [id,p]:it->second.parts)if(id>=400&&id<430)
                    for(auto& point:p.v)point=point+Point{-.5,1.};
        }
        return it->second;
    }
public:
    View view;
    explicit Player(int height):page(height*61/45,height){
        cairo_scale(page.ctx,height/360.,height/360.);
    }
    Sheet& draw(Cue cue){
        if(cue.drawing<6277||cue.drawing>=6517)
            throw std::out_of_range("Outside the bow shot");
        auto ctx=page.ctx;
        Layer save(ctx);
        Brush b(ctx);
        if(view.set)stage.paint(ctx,cue);
        else b.paint(0x808080);
        int n=cue.drawing;
        auto& prev=at(n-1);auto& now=at(n);auto& next=at(n+1);auto& after=at(n+2);
        std::vector<Part> parts;
        for(auto& [id,p]:now.parts)if(view.visible(p.cast))
            parts.push_back(perform(id,prev,now,next,after,key(n),key(std::min(n+1,6516)),cue.phase()));
        order(parts);
        if(view.lit){
            auto brow=mix(look(key(n)).temple,look(key(std::min(6516,n+1))).temple,cue.phase());
            Moonlight light(b,brow);
            light.paint(parts);
        }else for(auto& p:parts)flat(b,p);
        page.check();
        return page;
    }
};
} // namespace fiddle

namespace assignment {using Player=fiddle::Player;}
