// Offline, single-threaded C++17 drawing. No input images or movie are loaded.
// The only optional output file is a new PNG. Otherwise stream BGR0 to stdout.
#include "scene.hpp"
#include <charconv>
#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>
using namespace cats;

namespace {
constexpr const char* usage =
    "cats [--view lit|flat|set] [--height 360|540|720|1080|1440|2160]\n"
    "     [--start 0..479] [--count N] [--png NEW.png] [--clock]\n"
    "     [--hide left|right|visitor] [--light-x 0..488] [--sky RRGGBB]\n";

int number(const std::string& value,int base=10) {
    int n{};
    auto end=value.data()+value.size();
    auto result=std::from_chars(value.data(),end,n,base);
    if(result.ec!=std::errc()||result.ptr!=end||n<0)
        throw std::invalid_argument("Expected a nonnegative number");
    return n;
}
cairo_status_t put(void* opaque,const unsigned char* data,unsigned int size) {
    return std::fwrite(data,1,size,static_cast<FILE*>(opaque))==size
        ?CAIRO_STATUS_SUCCESS:CAIRO_STATUS_WRITE_ERROR;
}
void still(const Sheet& frame, const std::string& name) {
    if(name.size()<=4||name.substr(name.size()-4)!=".png")
        throw std::invalid_argument("Choose a new .png file");
    FILE *file=std::fopen(name.c_str(),"wbx");
    if(!file)throw std::runtime_error("Could not reserve a new PNG file");
    auto status=cairo_surface_write_to_png_stream(frame.surface,put,file);
    if(std::fclose(file)!=0||status!=CAIRO_STATUS_SUCCESS){
        std::remove(name.c_str());
        throw std::runtime_error("PNG write failed");
    }
}
}

int main(int argc,char** argv) try {
    Style style;
    int start=0,count=-1,height=1080;
    bool clock=false;
    std::string view="lit",png;
    for(int i=1;i<argc;++i) {
        const std::string key=argv[i];
        if(key=="--help"){std::fputs(usage,stdout);return 0;}
        if(key=="--clock"){clock=true;continue;}
        if(++i>=argc)throw std::invalid_argument("Missing option value");
        const std::string v=argv[i];
        if(key=="--view")view=v;
        else if(key=="--start")start=number(v);
        else if(key=="--count")count=number(v);
        else if(key=="--height")height=number(v);
        else if(key=="--png"){if(v.empty())throw std::invalid_argument("PNG path");png=v;}
        else if(key=="--light-x"){
            style.lightX=number(v);
            if(style.lightX>488)throw std::invalid_argument("Light outside the set");
        } else if(key=="--sky") {
            if(v.size()!=6)throw std::invalid_argument("Expected a six-digit sky colour");
            style.sky=number(v,16);
        } else if(key=="--hide"){
            if(v=="left")style.left=false;
            else if(v=="right")style.right=false;
            else if(v=="visitor")style.visitor=false;
            else throw std::invalid_argument("Unknown performer");
        } else throw std::invalid_argument("Unknown option "+key);
    }
    if(view=="flat")style.flat=true;
    else if(view=="set")style.left=style.right=style.visitor=false;
    else if(view!="lit")throw std::invalid_argument("Unknown view");
    if(height!=360&&height!=540&&height!=720&&height!=1080&&height!=1440&&height!=2160)
        throw std::invalid_argument("Unsupported frame size");
    if(count<0)count=png.empty()?frames-start:1;
    if(start>=frames||count<=0||count>frames-start||(!png.empty()&&(count!=1||clock)))
        throw std::invalid_argument("Invalid frame selection");
    if(clock){
        std::puts("local_frame,film_frame,source_drawing,phase");
        for(int n=start;n<start+count;++n){
            const Cue time=sample(n);
            std::printf("%d,%d,%d,%.9f\n",n,time.globalFrame,time.drawing,time.phase());
        }
        return 0;
    }
    if(png.empty()&&isatty(fileno(stdout)))throw std::invalid_argument("Pipe raw frames or choose --png");
    Scene film(height,style);
    for(int n=start;n<start+count;++n){
        auto& frame=film.draw(n);
        if(!png.empty()){still(frame,png);return 0;}
        const size_t size=size_t(height)*frame.width*4;
        if(std::fwrite(frame.data(),1,size,stdout)!=size)throw std::runtime_error("Short frame write");
    }
    if(std::fflush(stdout)!=0)throw std::runtime_error("Output error");
    return 0;
} catch(const std::exception& e){
    std::fprintf(stderr,"%s\n%s",e.what(),usage);return 1;
}
