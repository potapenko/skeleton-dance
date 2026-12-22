// Private inspection bridge. Read one validated camera sheet from stdin.
// Stream consecutive RGB surfaces directly to the local comparison tool.
#include "program.hpp"
#include <iostream>
#include <unistd.h>

int main(int argc,char** argv) try {
    if(argc!=3 || isatty(fileno(stdout)))throw std::runtime_error("inspect HEIGHT LAYER < cues > bgra");
    const int h=std::stoi(argv[1]);
    if(h!=360 && h!=720 && h!=1080 && h!=2160)throw std::runtime_error("Invalid inspection grid");
    std::string layer(argv[2]);
    assignment::Player stage(h);
    playphraseme::Cue cue{};
    while(std::cin>>cue.globalFrame>>cue.drawing>>cue.step>>cue.interval) {
        if(cue.drawing<6517||cue.drawing>=6697||cue.globalFrame<16309||cue.globalFrame>=16759||
           cue.step<0||cue.step>=cue.interval)throw std::runtime_error("Invalid split observation");
        cue.held=cue.drawing==6696;
        auto& picture=stage.observe(cue,layer);
        if(std::fwrite(picture.data(),4,picture.width*picture.height,stdout)
           !=std::size_t(picture.width*picture.height))throw std::runtime_error("Short inspection");
    }
    return std::cin.eof()?0:1;
} catch(const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
