// Print camera-space checks independently of the final encoder. Pass the
// actual global slots in playback order for warm and cold launch tests.
#include "program.hpp"
#include <cstdio>
#include <iostream>
#include <unistd.h>

int main(int argc,char** argv)try{
    if(argc<5||isatty(fileno(stdout)))throw std::invalid_argument("mode height first stop > frames.bgra");
    const std::string which=argv[1];
    int height=std::stoi(argv[2]),start=std::stoi(argv[3]),stop=std::stoi(argv[4]);
    if(start<12848||stop>13486||stop<=start||height%360||height<360||height>2160)
        throw std::invalid_argument("Invalid inspection range or scale");
    landing::View view;
    if(which=="flat"||which=="carrier"||which=="partner"){
        view.set=false;
        view.flat=true;
        view.carrier=which!="partner";view.partner=which!="carrier";
    }else if(which=="set"){view.partner=view.carrier=false;}
    else if(which!="lit")throw std::invalid_argument("Expected flat, carrier, partner, set or lit");
    landing::Book times;
    landing::Player player(height);
    int n=5134;
    for(int j=start;j<stop;++j){
        while(n<5388&&times.at(n+1).frame<=j)++n;
        int begin=times.at(n).frame;
        auto& frame=player.draw({j,n,j-begin,n==5388?2:times.at(n+1).frame-begin,n==5388},view);
        if(!std::fwrite(frame.data(),frame.width*frame.height*4,1,stdout))
            throw std::runtime_error("Short inspection stream");
    }
    return std::fflush(stdout)!=0;
} catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}
