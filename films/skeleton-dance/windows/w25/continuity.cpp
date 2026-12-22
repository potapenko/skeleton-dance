// Stream the actual player in isolation at two samples per camera unit.
#include "program.hpp"
#include <iostream>

int main(int argc,char** argv) try{
    if(argc!=2)throw std::invalid_argument("Select player, bow, cat or all");
    std::string layer=argv[1];
    bool all=layer=="all";
    if(!all&&layer!="player"&&layer!="bow"&&layer!="cat")
        throw std::invalid_argument("Unrecognised layer");
    fiddle::Player stage(720);
    stage.view={false,all||layer=="player",all||layer=="cat",all||layer=="bow",false};
    int slot,drawing,step,interval;
    while(std::cin>>slot>>drawing>>step>>interval){
        auto& sheet=stage.draw({slot,drawing,step,interval,drawing==6516});
        if(std::fwrite(sheet.data(),4,976*720,stdout)!=976*720)return 3;
        std::fflush(stdout);
    }
}catch(const std::exception& e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
