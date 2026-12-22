// Stream selected observations from the production entry point. No GUI.
#include "program.hpp"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <unistd.h>

int main(int argc,char** argv) try {
    if(argc!=3||isatty(fileno(stdout)))
        throw std::invalid_argument("test HEIGHT unlit|scenery|isolated|print < drawing-and-step > bgra");
    int height=std::stoi(argv[1]);
    if(height!=360&&height!=720&&height!=1080&&height!=2160)
        throw std::invalid_argument("Use the camera or a whole multiple");
    auto view=std::string(argv[2]);
    const std::map<std::string,laugh::Pass> modes={
        {"unlit",laugh::Pass::Unlit},{"scenery",laugh::Pass::Scenery},
        {"isolated",laugh::Pass::Isolated},{"print",laugh::Pass::Print}};
    auto pass=modes.at(view);
    assignment::Player player(height);
    int drawing,step;
    while(std::cin>>drawing>>step){
        auto cue=player.cue(drawing,step);
        if(drawing<5893||drawing>=6277||step<0||step>=cue.interval)
            throw std::out_of_range("Outside laugh");
        auto& frame=player.project(cue,pass);
        auto size=std::size_t(height)*frame.width*4;
        if(std::fwrite(frame.data(),1,size,stdout)!=size||std::fflush(stdout))
            throw std::runtime_error("Short projection");
    }
    return 0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
