#pragma once
#include "scene.hpp"
#include "turf.hpp"

namespace playphraseme::depth {

// The rail seats are measured in the drawing. Their distance along a
// stake determines the projected section of the wood at that joint.
struct Stake {
    Point tip,base;
    double thickness;
};
struct Support {
    Point joint;
    double spacing;
    Stake rear,front;
};
struct Course {
    double level;
    double width;
    double sag;
};

struct Fence : Turf {
    using Turf::Turf;
    static Point seat(const Support& at,const Course& rail){
        return at.joint+Point{0,at.spacing*rail.level};
    }
    static double thickness(const Support& at,const Course& rail){
        return at.spacing*rail.width;
    }
    // A bent strip has a darker underside and a fading reflection along
    // its upper edge. The sharp ends of the rails meet under the posts.
    void rail(const Support& from,const Support& to,Course course,Color lit,Color dark){
        Point a=seat(from,course),b=seat(to,course);
        double l=thickness(from,course)*.5,r=thickness(to,course)*.5;
        if(!(l>0&&r>0&&b.x>a.x))throw std::invalid_argument("Invalid rail seats");
        double sag=course.sag*(b.x-a.x);
        Point p=mix(a,b,.29)+Point{0,sag},q=mix(a,b,.77)+Point{0,.83*sag};
        auto bandAt=[&](double offset,double size,Color col,double strength){
            Point v=normal(b-a);
            band(a+v*(offset*l),p+v*(offset*lerp(l,r,.29)),q+v*(offset*lerp(l,r,.77)),
                 b+v*(offset*r),l*size,lerp(l,r,.25)*size,lerp(l,r,.78)*size,r*size,36);
            fill(col,strength);
        };
        bandAt(.34,1.27,tone(dark,55),.87);
        bandAt(-.24,.81,tone(lit,188),.96);
        if(!flat)bandAt(-.83,.22,blend(lit,0xffefc6,.63),.82);
    }
    void brace(Stake post,Color lit,Color dark){
        Point a=post.tip,b=post.base;
        if(!(b.y>a.y&&post.thickness>0))throw std::invalid_argument("Unplanted brace");
        double w=post.thickness*.5;
        Point n=normal(b-a);
        if(n.x>0)n=n*(-1);
        Point c1=mix(a,b,.23)-n*.14,c2=mix(a,b,.71)+n*.26;
        band(a,c1,c2,b,w*.84,w*.91,w*1.13,w*1.19);
        Gradient wood(a.x,a.y,b.x,b.y);
        wood.at(0,lit);wood.at(.5,blend(lit,dark,.12));
        wood.at(.82,blend(lit,dark,.28));wood.at(1,dark,.52);
        wash(wood,166);
        band(a-n*(w*.74),c1-n*(w*.89),c2-n*w,b-n*w,w*.35,w*.45,w*.52,.1);
        fill(tone(dark,69),.83);
        if(!flat){
            band(a+n*(w*.6),c1+n*(w*.47),c2+n*(w*.63),b+n*w,.23,.37,.23,0);
            fill(blend(lit,0xffebbc,.53),.86);
        }
    }
    template<std::size_t N,std::size_t M>
    void build(const std::array<Support,N>& posts,const std::array<Course,M>& rails,
               Color lit,Color dark,Color ground){
        static_assert(N>=2&&M>0,"A run needs two supports and at least one course");
        auto foot=[&](const Stake& stake,std::size_t i,bool front){
            const Point p=stake.base;
            double w=stake.thickness*.64;
            return Foot{{p.x-w,p.y},{p.x+w,p.y+.08},.39,unsigned(i*3517+(front?519:1283))};
        };
        for(std::size_t i=0;i<N;++i){
            const auto& post=posts[i];
            contact(foot(post.rear,i,false),dark,.64);
            brace(post.rear,blend(lit,dark,.21),dark);
        }
        for(auto course:rails)for(std::size_t i=1;i<N;++i)
            rail(posts[i-1],posts[i],course,lit,dark);
        for(std::size_t i=0;i<N;++i){
            const auto& post=posts[i];
            auto f=foot(post.front,i,true);
            contact(f,dark,.77);
            brace(post.front,lit,dark);
            fringe(f,2.6,dark,ground,.69);
            fringe(foot(post.rear,i,false),1.92,dark,ground,.52);
        }
    }
};
} // namespace playphraseme::depth
