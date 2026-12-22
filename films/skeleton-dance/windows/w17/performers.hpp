#pragma once
#include "motion.hpp"

namespace quartet {
struct Performer:Brush,Dancer {
    static constexpr Color pen=0x0a0820;
    bool flat;
    Performer(cairo_t* ctx,const Book& data,const Cue& cue,int j,bool unlit)
        :Brush(ctx),Dancer(data,cue,j),flat(unlit){}
    void shape(const Path& p){
        if(p.size()<3)return;
        m(mix(p.front(),p.back(),.5));
        for(std::size_t i=0;i<p.size();++i){
            Point a=p[(i+p.size()-1)%p.size()],v=p[i],z=p[(i+1)%p.size()];
            b(mix(a,v,.84),mix(z,v,.84),mix(v,z,.5));
        }
        close();
    }
    void dark(int id){
        shape(path(id));fill(flat?0x121212:pen);
    }
    void under(int id,double weight){
        shape(path(id));color(flat?0x151515:pen);
        cairo_fill_preserve(c);
        stroke(2.*weight,flat?0x151515:pen);
    }
    void ivory(int id,const Gradient& field){
        shape(path(id));
        if(flat)fill(0xdedede);else fill(field);
    }
    // A single light covers a whole bone and both flares. Bounded alpha
    // groups contain only the shapes just constructed by this performer.
    void inlay(int first,int count,Point glow,double size){
        std::vector<Path> shapes;
        double x0=900,y0=900,x1=-900,y1=-900;
        for(int i=0;i<count;++i){
            auto current=path(first+i);
            for(auto p:current){
                x0=std::min(x0,p.x);x1=std::max(x1,p.x);
                y0=std::min(y0,p.y);y1=std::max(y1,p.y);
            }
            shapes.emplace_back(std::move(current));
        }
        if(x0>=x1||y0>=y1)return;
        auto paths=[&]{
            for(const auto& points:shapes){shape(points);fill(flat?0xdedede:0xffffff);}
        };
        if(flat){paths();return;}
        Layer local(c);
        cairo_rectangle(c,x0-1,y0-1,x1-x0+2,y1-y0+2);clip();
        Gradient g(glow.x,glow.y,size);
        g.at(0.,0xfff8dc);g.at(.42,0xffedc4);g.at(.8,0xe5d0a8);g.at(1.,0xd3bf9f);
        silhouette(paths,g,{.48,.96},0xfffae6,.86);
    }
    void spine(){
        // The common core behind the short transverse links reaches each
        // moving surface. Only its exposed portion can receive light.
        for(bool neck:{false,true}){
            auto p=path(neck?0:20),q=path(neck?23:50);
            Point a=neck?p[42]:p[30],b=neck?mix(q.front(),q.back(),.5):q.front();
            if(b.y<=a.y)continue;
            lineTo(a,b,6.4,flat?0x151515:pen);
            lineTo(a,b,4.4,flat?0xdedede:0xf0dcb5);
        }
        for(int id=35;id<44;++id){
            auto v=path(id);
            if(v.empty())continue;
            under(id,.96);
            auto p=v.front();
            Gradient g(p.x-3.,p.y-2.,12.);
            g.at(0.,0xfff3d1);g.at(.55,0xf1d9ae);g.at(1.,0xdac39e);
            ivory(id,g);
        }
    }
    void skull(){
        Axis guide=axis(0);
        Point p=guide.root;
        under(0,1.47);
        Gradient g(p.x-5.,p.y-12.,36.);
        g.at(0.,0xfffdec);g.at(.34,0xfff0ce);g.at(.69,0xefd9b6);
        g.at(.88,0xddc99f);g.at(1.,0xb0afaf);
        ivory(0,g);
        for(int i=1;i<=2;++i)dark(i);
        Layer jaw(c);
        shape(path(0));clip();
        for(int i=3;i<14;++i)dark(i);
    }
    void trunk(){
        Point p=axis(20).root;

        under(20,.9);
        for(int id:{23,24})under(id,1.25);
        for(int id:{33,34}){
            shape(path(id));fill(flat?0x646464:0x8e7e83);
        }
        inlay(21,12,{p.x-4.,p.y+10.},39.);
    }
    void basin(){
        // Keep a tongue of pelvis under the femur head, including where
        // that joint passes in front of a hand. The closest point is on
        // this performer's current waist, in the same camera coordinates.
        Point p=hinge(9);
        auto pelvis=path(50);
        for(int id:{10,14}){
            Point socket=hinge(id);
            shape(pelvis);
            bool within=cairo_in_fill(c,socket.x,socket.y);
            cairo_new_path(c);
            if(within)continue;
            Point edge=pelvis[0];
            for(auto v:pelvis)if(magnitude(v-socket)<magnitude(edge-socket))edge=v;
            Point ray=socket-edge;
            double gap=magnitude(ray);
            if(gap<2.7)continue;
            Point inside=edge-ray*(2.6/gap);
            lineTo(inside,socket,8.4,flat?0x151515:pen);
            lineTo(inside,socket,5.8,flat?0xdedede:0xf6e1b8);
        }
        under(50,1.24);
        inlay(50,1,{p.x-6.,p.y-7.},29.);
    }
    void limb(int group){
        for(int i=0;i<5;++i)under(group+i,i==4?1.13:1.27);
        Point a=hinge(parent(group)),b=hinge(parent(group)+2);
        inlay(group,5,mix(a,b,.37)+Point{-3.,-4.},std::max(38.,magnitude(b-a)*.87));
        if(group>=200)foldLine(group);
        // The entering drawing shows two lobes at the end of each shaft.
        // Leave the lifted thigh in front of the hand and keep the paired
        // tips visible across the first turn and its return.
        const int k=key();
        if(k>=3974&&k<=3978){
            auto ends=path(group+3);
            shape(ends);
            color(flat?0x151515:pen);
            cairo_fill_preserve(c);
            stroke(2.63,flat?0x151515:pen);
            Point joint=hinge(parent(group)+1);
            inlay(group+3,1,joint+Point{-1.4,-1.5},8.);
        }
    }
    // Where the shin folds back on the thigh, both facing outlines
    // remain visible. Stop at the knee flare and at the first real gap.
    void foldLine(int group){
        auto hip=hinge(parent(group)),knee=hinge(parent(group)+1);
        auto ankle=hinge(parent(group)+2);
        auto u=hip-knee,v=ankle-knee;
        if(magnitude(u)<10||magnitude(v)<10)return;
        auto rad=std::abs(smallerTurn(bearing(u),bearing(v)));
        if(rad>.48)return;
        auto near=path(group+1),far=path(group);
        if(near.size()!=50||far.size()!=50)return;
        auto edge=[&](const Path& side,int j,Point towards){
            auto a=side[j],b=side[49-j];
            return magnitude(a-towards)<magnitude(b-towards)?a:b;
        };
        bool open=false;
        for(int j=3;j<=22;++j){
            Point p=edge(near,j,hip);
            double h=std::clamp(((p.x-knee.x)*u.x+(p.y-knee.y)*u.y)/(u.x*u.x+u.y*u.y),.0,1.);
            auto q=edge(far,24-int(std::round(h*24.)),ankle);
            if(magnitude(p-q)>5.){if(open)break;continue;}
            auto mid=mix(p,q,.5);
            if(open)l(mid);else m(mid);
            open=true;
        }
        if(open)stroke(1.04,flat?0x151515:pen);
    }
    void hand(int group){
        Point v=axis(group+20).root;
        Gradient g(v.x-1,v.y-1,24.);
        g.at(0,0xfff6d6);g.at(.58,0xffe3bd);g.at(1.,0xddc99f);
        for(int i=0;i<5;++i)under(group+10+i,1.01);
        for(int i=0;i<5;++i)ivory(group+10+i,g);
        under(group+20,1.13);ivory(group+20,g);
        Layer curled(c);
        shape(path(group+20));clip();
        for(int i=21;i<27;++i)dark(group+i);
    }
    void foot(int group){
        under(group+10,1.14);
        auto pivot=axis(group+10);
        inlay(group+10,1,pivot.root+turn({14.,0.},pivot.angle)+Point{-1.,-3.},27.);
        Layer toes(c);
        shape(path(group+10));clip();
        for(int i=11;i<=16;++i)dark(group+i);
    }
    void play(){
        const int k=key();
        spine();
        const bool grip=(4109<=k&&k<=4124);
        bool leftFront=!(k>=4057&&k<=4058)&&!(k>=3981&&k<=3988);
        if(k>=4116&&k<=4124)leftFront=true;
        int front=leftFront?200:250,back=450-front;
        limb(100);limb(150);
        trunk();
        if(!grip){hand(100);hand(150);}
        basin();
        limb(back);
        if(k!=4115)foot(back);
        limb(front);foot(front);
        if(k==4115)foot(back);
        if(grip){hand(100);hand(150);}
        skull();
    }
};

struct Cast {
    Book data;
    void paint(cairo_t* ctx,const Cue& cue,int performers=15,bool unlit=false) const {
        Layer layer(ctx);
        for(int j=0;j<4;++j){
            if(performers&(1<<j))Performer(ctx,data,cue,j,unlit).play();
        }
    }
};
} // namespace quartet
