// Inspect the same player outside the production encoder. Read cue rows
// from the packet's clock and stream one opaque sheet at a time.
#include "program.hpp"
#include <cstdio>
#include <iostream>
#include <unistd.h>

int main(int argc,char** argv) try {
    if(argc!=3||isatty(fileno(stdout)))throw std::invalid_argument(
        "measure HEIGHT print|flat|solo1|solo2|solo3|solo4|roll|set < cues > pictures.bgra");
    int height=std::stoi(argv[1]);
    if(height!=360&&height!=720&&height!=1080&&height!=2160)
        throw std::invalid_argument("Use a supported drawing scale");
    assignment::Player player(height);
    std::string layer(argv[2]);
    playphraseme::Cue cue{0,0,0,1,false};
    while(std::cin>>cue.globalFrame>>cue.drawing>>cue.step>>cue.interval){
        if(cue.interval<1||cue.step<0||cue.step>=cue.interval)
            throw std::out_of_range("Invalid sample");
        auto& picture=player.study(cue,layer);
        size_t bytes=static_cast<size_t>(picture.width)*picture.height*4;
        if(std::fwrite(picture.data(),1,bytes,stdout)!=bytes)
            throw std::runtime_error("Incomplete drawing");
    }
    if(!std::cin.eof())throw std::runtime_error("Incomplete cue");
    return 0;
} catch(std::exception const& error) {
    std::fprintf(stderr,"%s\n",error.what());
    return 1;
}
