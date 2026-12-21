// Optional four-way comparison. Only this program reads reference pixels.
// Each reference stream is prepared sequentially at one panel's dimensions.
#include "scene.hpp"
#include "../../engine/press.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
using namespace cats;

namespace {
struct Stream {
    FILE* file;
    Sheet panel;
    Stream(const char* name,int w,int h):file(std::fopen(name,"rb")),panel(w,h){
        if(!file)throw std::runtime_error("Missing comparison plane");
    }
    ~Stream(){std::fclose(file);}
    void read() {
        size_t bytes=4*panel.width*panel.height;
        if(std::fread(panel.data(),1,bytes,file)!=bytes)throw std::runtime_error("Short comparison");
        cairo_surface_mark_dirty(panel.surface);
    }
    void finish() {
        if(std::fgetc(file)!=EOF||std::ferror(file))throw std::runtime_error("Check comparison length");
    }
};

void header(Brush& d,double x,double y,double w,const char* name,const char* legend,Color accent) {
    Layer keep(d.c);
    d.shift(x,y);
    d.scale(w/976.,w/976.);
    d.color(accent);cairo_rectangle(d.c,23,16,3,25);cairo_fill(d.c);
    cairo_select_font_face(d.c,"Helvetica",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(d.c,22.5);
    d.move(42,36);d.color(0xf7f4ee);cairo_show_text(d.c,name);
    cairo_select_font_face(d.c,"Helvetica",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(d.c,19.5);
    cairo_text_extents_t r;
    cairo_text_extents(d.c,legend,&r);
    d.move(951-r.width,35.);d.color(accent);cairo_show_text(d.c,legend);
}
}

int main(int argc,char** argv) try {
    const bool revised=argc>1 && std::string(argv[argc-1])=="--overlay";
    if(revised)--argc;
    if((argc!=5&&argc!=6)||isatty(fileno(stdout)))throw std::runtime_error(
       "review panel-height reference.raw previous.raw current.raw [NEW.y] > proof.raw");
    const int h=std::atoi(argv[1]);
    if(h!=360&&h!=540&&h!=720&&h!=1080)throw std::runtime_error("Invalid panel height");
    const bool native=argc==6;
    if(native&&h!=1080)throw std::runtime_error("Native proof requires 1080-line panels");
    const int w=h*61/45,bar=native?90:h*56/720;
    const int gutter=native?0:4;
    using Output=Press<2928,2340>;
    auto print=native?std::make_unique<Output>(argv[5]):nullptr;
    Stream scan(argv[2],w,h),previous(argv[3],w,h),current(argv[4],w,h);
    Sheet output(2*w+gutter,2*(h+bar));
    Style plain;plain.flat=true;
    Scene construction(h,plain);
    Brush d(output.ctx);
    d.paint(0x0d0e20);
    header(d,0,0,w,"Original","1929   /   source exposures",0xc2c5db);
    header(d,w+gutter,0,w,revised?"First C++ pass":"Moonlight",
           revised?"Original scene study":"Previous preview   /   SVG",0xcab3fb);
    header(d,0,h+bar,w,revised?"50 / 50":"C++ drawing",
           revised?"Source + revision":"Flat colours",0x87ded6);
    header(d,w+gutter,h+bar,w,revised?"Revised C++":"C++ lighting",
           revised?"":"Final scene",0xffda94);
    auto place=[&](Sheet& frame,int x,int y) {
        // Input BGR0 is unpremultiplied. Only its three colour bytes have meaning.
        auto src=frame.data();
        auto dst=output.data();
        for(int row=0;row<h;++row)
            std::copy_n(src+size_t(4*w)*row,4*w,
                        dst+4*(size_t(output.width)*(y+row)+x));
        cairo_surface_mark_dirty(output.surface);
    };
    int held=-1;
    for(int n=0;n<frames;++n){
        int now=int(exposure(n));
        if(now!=held){scan.read();held=now;place(scan.panel,0,bar);}
        previous.read();current.read();
        place(previous.panel,w+gutter,bar);
        if(revised) {
            // Both images already occupy the same camera grid. Do not
            // search for a matching pose, move a crop or register a face.
            auto a=scan.panel.data(),b=current.panel.data();
            auto dst=output.data()+4*size_t(output.width)*(h+2*bar);
            for(int j=0;j<h;++j,dst+=4*output.width){
                for(int i=0;i<4*w;++i)dst[i]=(int(*a++)+int(*b++)+1)/2;
            }
            cairo_surface_mark_dirty(output.surface);
            Layer restore(d.c);
            d.color(0x0d0e20);
            cairo_rectangle(d.c,w+gutter,h+bar,w,bar);cairo_fill(d.c);
            const std::string clock="Drawing "+std::to_string(now)+"   /   Frame "+std::to_string(n);
            header(d,w+gutter,h+bar,w,"Revised C++",clock.c_str(),0xffda94);
        } else place(construction.draw(n),0,h+2*bar);
        place(current.panel,w+gutter,h+2*bar);
        if(print){print->send(output);continue;}
        size_t bytes=4*size_t(output.width)*output.height;
        if(std::fwrite(output.data(),1,bytes,stdout)!=bytes)throw std::runtime_error("Short write");
    }
    scan.finish();previous.finish();current.finish();
    if(print)print->finish();
    return std::fflush(stdout)!=0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());return 1;
}
