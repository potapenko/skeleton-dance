#include "scene.hpp"
#include "../../engine/press.hpp"
#include <unistd.h>

int main(int argc,char** argv) try {
    using namespace cats;
    if(argc!=2||isatty(fileno(stdout)))throw std::runtime_error("print NEW.y > output.yuv");
    Press<2928,2160> print(argv[1]);
    Scene stage(2160);
    for(int n=0;n<frames;++n)print.send(stage.draw(n));
    print.finish();
    return 0;
} catch(const std::exception& e){
    std::fprintf(stderr,"%s\n",e.what());return 1;
}
