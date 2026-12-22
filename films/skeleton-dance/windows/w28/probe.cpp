// Supply "global drawing step interval" rows on stdin, one per observation.
// Output concatenated native BGR0 frames to a pipe for private checks.
#include "program.hpp"
#include <cstdio>
#include <unistd.h>

int main(int argc,char** argv)try{
    using namespace playphraseme;
    if(argc!=3||isatty(fileno(stdout)))throw std::invalid_argument("probe HEIGHT VIEW < schedule > frames.bgr");
    int h=std::stoi(argv[1]), mode=std::stoi(argv[2]);
    if((h!=360&&h!=720&&h!=2160)||mode<0||mode>4)throw std::invalid_argument("Unexpected size or view");
    w28::Scene scene(h,static_cast<w28::View>(mode));
    Cue c{};
    while(std::scanf("%d%d%d%d",&c.globalFrame,&c.drawing,&c.step,&c.interval)==4){
        c.held=c.drawing==7116||c.drawing==7236;
        Sheet& out=scene.draw(c);
        size_t count=size_t(out.height)*out.width;
        if(std::fwrite(out.data(),4,count,stdout)!=count)throw std::runtime_error("Short probe");
    }
    return 0;
}catch(const std::exception& error){
    std::fprintf(stderr,"%s\n",error.what());
    return 1;
}
