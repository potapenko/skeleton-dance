#pragma once
#include "distance.hpp"
#include <functional>
#include <string>
#include <string_view>

namespace playphraseme::depth {

// The artist sets these in camera units after reading the scene. Distance
// is relative optical depth, 0 at the near edge and 1 at the skyline.
enum class Material { soil, stone, timber, foliage, plaster, sky, metal, silk, actor };
enum class Relation { independent, planted, carried, suspended };
struct Bounds { Point lo,hi; };
struct Object {
    std::string name;
    Material material;
    double distance;
    Relation relation=Relation::independent;
    std::string support{};
    // A measured open gap limits the radius so fine lines stay distinct.
    double smallestGap=0;
};

struct Camera {
    double travel=0;
    double focus=.64;

    // The registered view has zero travel. A demonstration may move the
    // eye laterally. Attached objects share their parent's projection.
    double offset(double depth)const{return travel*(depth-focus);}
    Point project(Point p,double depth)const{return p+Point{offset(depth),0};}
};

struct Air {
    Color colour;
    double extinction;
    double diffusion;
    double scatter;
    double veil(double depth)const{
        return 1.-std::exp(-extinction*depth*depth);
    }
    Color through(Color colourAtSurface,double depth)const{
        return blend(colourAtSurface,colour,veil(depth));
    }
    double radius(Material material,double depth)const{
        // The top surface of the grass and the actor ink must stay legible.
        switch(material){
            case Material::foliage:return diffusion*depth*depth*.76;
            case Material::timber:return diffusion*depth*depth;
            case Material::stone:return diffusion*depth*depth*.88;
            default:return 0.;
        }
    }
};

struct Exposure {
    Object object;
    Bounds box;
    double shift;
    double blur;
    double transmission;
    Color colour(Color base,const Air& air)const{return blend(base,air.colour,1.-transmission);}
};

// A scene contains relationships and draw operations, never earlier frames.
// Its public records can be inspected without drawing or sampled by name to
// isolate any part. A stable sort preserves the authored overlap on a plane.
class Scene {
    struct Item {
        Exposure exposure;
        std::function<void(const Exposure&)> draw;
    };
    std::vector<Item> items;
    Camera camera;
    Air air;
    const Exposure* find(std::string_view name)const{
        for(const auto& item:items)if(item.exposure.object.name==name)return &item.exposure;
        return nullptr;
    }
public:
    Scene(Camera camera,Air air):camera(camera),air(air){
        if(!std::isfinite(camera.travel)||!(camera.focus>=0&&camera.focus<=1)||
           !(air.extinction>=0&&std::isfinite(air.extinction))||
           !(air.diffusion>=0&&std::isfinite(air.diffusion))||
           !(air.scatter>=0&&air.scatter<=1))throw std::invalid_argument("Invalid viewing conditions");
    }
    const Exposure& at(std::string_view name)const{
        const auto* item=find(name);
        if(!item)throw std::invalid_argument("Unknown support or object");
        return *item;
    }
    template<class F> void add(Object object,Bounds box,F draw){
        if(object.name.empty()||find(object.name))throw std::invalid_argument("Repeated or empty object name");
        if(!(box.lo.x<box.hi.x&&box.lo.y<box.hi.y))throw std::invalid_argument("Missing object bounds");
        if(object.relation==Relation::independent){
            if(!object.support.empty())throw std::invalid_argument("Unexpected support");
        }else{
            const auto& parent=at(object.support).object;
            if(object.relation==Relation::planted&&parent.material!=Material::soil)
                throw std::invalid_argument("A planted body needs a ground surface");
            object.distance=parent.distance;
        }
        double z=object.distance;
        if(!(z>=0&&z<=1))throw std::invalid_argument("Invalid scene depth");
        auto radius=air.radius(object.material,z);
        if(object.smallestGap<0)throw std::invalid_argument("Negative clearance");
        if(object.smallestGap>0)radius=std::min(radius,.20*object.smallestGap);
        items.push_back({{object,box,camera.offset(z),radius,1.-air.veil(z)},draw});
    }
    template<class F> void visit(F inspect)const{
        for(const auto& item:items)inspect(item.exposure);
    }
private:
    std::vector<const Item*> ordered(std::string_view isolate)const{
        if(!isolate.empty())at(isolate);
        std::vector<const Item*> stack;
        for(const auto& item:items){
            if(isolate.empty()||isolate==item.exposure.object.name)stack.push_back(&item);
        }
        std::stable_sort(stack.begin(),stack.end(),[](auto a,auto b){
            return a->exposure.object.distance>b->exposure.object.distance;
        });
        return stack;
    }
public:
    // A second view of the same geometry. Use a flat stage so its shadows
    // and reflected light do not change the distance of the ground below.
    void depthMap(cairo_t* c)const{
        Layer restore(c);
        for(auto item:ordered({})){
            const auto& e=item->exposure;
            Layer keep(c);
            cairo_translate(c,e.shift,0);
            cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
            item->draw(e);
            auto mask=cairo_pop_group(c);
            double value=1.-e.object.distance;
            cairo_set_source_rgb(c,value,value,value);cairo_mask(c,mask);
            cairo_pattern_destroy(mask);
        }
    }
    void draw(cairo_t* c,bool flat,std::string_view isolate={})const{
        for(auto item:ordered(isolate)){
            const auto& e=item->exposure;
            Layer keep(c);cairo_translate(c,e.shift,0);
            if(flat||e.blur<.05)item->draw(e);
            else Distance::layer(c,false,e.box.lo,e.box.hi,e.blur,air.scatter*e.object.distance,
                                 [&]{item->draw(e);});
        }
    }
};
} // namespace playphraseme::depth
