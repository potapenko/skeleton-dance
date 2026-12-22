#include "program.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

using namespace playphraseme;
using namespace playphraseme::depth;

namespace {
const char* material(Material type){
    switch(type){
        case Material::soil:return "soil";
        case Material::stone:return "stone";
        case Material::timber:return "timber";
        case Material::foliage:return "foliage";
        case Material::plaster:return "plaster";
        case Material::sky:return "sky";
        case Material::metal:return "metal";
        case Material::silk:return "silk";
        case Material::actor:return "actor";
    }
    throw std::logic_error("Unknown material");
}
const char* connection(Relation relation){
    switch(relation){
        case Relation::independent:return "independent";
        case Relation::planted:return "planted";
        case Relation::carried:return "carried";
        case Relation::suspended:return "suspended";
    }
    throw std::logic_error("Unknown attachment");
}
void inventory(const Scene& scene){
    std::cout<<"object,material,relation,support,distance,transmission,radius,shift\n";
    scene.visit([](const Exposure& e){
        const auto& part=e.object;
        std::cout<<part.name<<','<<material(part.material)<<','<<connection(part.relation)
                 <<','<<part.support<<','<<part.distance<<','<<e.transmission
                 <<','<<e.blur<<','<<e.shift<<'\n';
    });
}
void checkNeutral(Sheet& page){
    auto pixels=page.data();
    int stride=cairo_image_surface_get_stride(page.surface);
    for(int y=0;y<page.height;++y){
        const auto* line=reinterpret_cast<const Color*>(pixels+y*stride);
        for(int x=0;x<page.width;++x){
            Color rgb=line[x]&0xffffffu;
            if(rgb!=(rgb&255u)*0x010101u)
                throw std::runtime_error("Coloured ink on a monochrome scene view");
        }
    }
}
void writeImage(Sheet& page,const char* output){
    page.check();
    if(cairo_surface_write_to_png(page.surface,output)!=CAIRO_STATUS_SUCCESS)
        throw std::runtime_error("Cannot save scene view");
}
} // namespace

int main(int argc,char** argv)try{
    if(argc<2)throw std::invalid_argument("Expected list, depth, flat, empty or isolate");
    std::string_view mode=argv[1];
    Sheet page(976,720);auto c=page.ctx;
    cairo_scale(c,2,2);
    bool flat=mode=="flat"||mode=="depth";
    midnight::Stage stage(c,flat,{});
    if(mode=="list"&&argc==2){inventory(stage.scene);return 0;}
    if(mode=="isolate"&&argc==4)stage.paint(false,argv[2]);
    else if((mode=="flat"||mode=="empty")&&argc==3)stage.paint(flat);
    else if(mode=="depth"&&argc==3){
        cairo_translate(c,0,-.75);
        stage.scene.depthMap(c);
    }else throw std::invalid_argument("Invalid scene view or output path");
    if(flat)checkNeutral(page);
    writeImage(page,argv[argc-1]);
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
