// Local witness projector for isolated studies. Supply rows from timeline.csv
// as global slot, camera drawing, step and exposure duration. Output is BGRA.
#include "program.hpp"
#include <cstdio>
#include <iostream>
#include <unistd.h>

int main(int argc,char** argv) try {
    if(argc!=3 || isatty(fileno(stdout)))
        throw std::runtime_error("inspect SCALE LAYERS < cues > frames.bgra");
    int scale=std::stoi(argv[1]);
    if(scale!=1 && scale!=2 && scale!=6)
        throw std::invalid_argument("Use camera, viewing or delivery scale");
    const std::string layers(argv[2]);
    auto has=[&](char layer){return layers.find(layer)!=std::string::npos;};
    lastbone::Layers show;
    show.flat=has('f');
    show.set=has('b');
    show.grave=has('g');
    show.stack=has('s');
    show.impact=has('d');
    show.feet=has('t');
    show.arm=has('a');
    show.iris=has('i');
    show.lettering=has('l');
    show.staff=has('m');
    lastbone::Scene scene(360*scale,show);
    int n,d,step,width;
    while(std::cin>>n>>d>>step>>width) {
        if(n<18989 || n>=19861 || d<7588 || d>=7936 || step<0 || step>=width)
            throw std::out_of_range("Invalid w30 observation");
        auto& s=scene.draw({n,d,step,width,d==7806 || d==7935});
        auto size=std::size_t(s.width)*s.height;
        if(std::fwrite(s.data(),4,size,stdout)!=size) return 1;
    }
    return std::cin.eof()?0:1;
} catch (const std::exception& exception) {
    std::fprintf(stderr,"%s\n",exception.what());
    return 1;
}
