// Dump a bounded range of registered projections on stdout. No window or
// video reader. Feed the exact anchors from timeline.csv on standard input.
#include "program.hpp"
#include <iostream>
#include <string>

int main(int argc,char** argv) try {
    if(argc!=3) throw std::invalid_argument("study HEIGHT MODE < cues > samples.bgra");
    std::string mode=argv[2];
    if (mode!="set" && mode!="flat" && mode!="player" && mode!="partner" &&
        mode!="sticks" && mode!="near" && mode!="far" && mode!="lit" && mode!="flat-yard")
        throw std::invalid_argument("Unknown projection mode");
    int height=std::stoi(argv[1]);
    if (height!=360 && height!=720 && height!=2160) throw std::invalid_argument("Unexpected grid");
    bool isolate=mode=="sticks" || mode=="near" || mode=="far";
    mallets::Player player(height,{mode=="set"||mode=="lit"||mode=="flat-yard",
        mode!="set" && mode!="partner" && !isolate,
        mode!="set" && mode!="player" && !isolate,
        mode!="set" && mode!="partner", mode!="lit"&&mode!="set",mode!="far",mode!="near"});
    int f,d,i,m;
    while(std::cin>>f>>d>>i>>m) {
        if(f<14069||f>=14747||i<0||i>=m) throw std::invalid_argument("Invalid sample");
        auto& sheet=player.draw({f,d,i,m,d==5892});
        std::cout.write(reinterpret_cast<const char*>(sheet.data()),4*sheet.width*height);
        if(!std::cout) throw std::runtime_error("Short write");
    }
    return std::cin.eof()?0:1;
} catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';
    return 1;
}
