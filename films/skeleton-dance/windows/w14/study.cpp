// Local projection tests. Read the owned positions from the private clock,
// never from a rounded frame-rate conversion or a second timing table.
#include "program.hpp"
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
using namespace assignment;

static std::array<int,137> readTimes(const char* path){
    std::ifstream input(path);
    std::string row;
    std::array<int,137> result{};
    int count=0;
    while(std::getline(input,row)){
        std::istringstream fields(row);
        std::string f[8];
        for(auto& item:f)std::getline(fields,item,',');
        if(f[7]!="owned")continue;
        int global=std::stoi(f[4]);
        if(std::stoi(f[1])!=3261+count || result.at(count)!=global-8161)
            throw std::runtime_error("Wrong timing");
        result.at(++count)=std::stoi(f[5])-8161;
    }
    if(count!=136||result.back()!=340)throw std::runtime_error("Incomplete timing");
    return result;
}

int main(int argc,char** argv)try{
    if(argc<3 || argc>6)throw std::invalid_argument(
        "study timeline.csv test | VIEW NEW-DIRECTORY HEIGHT [LOCAL]");
    auto offsets=readTimes(argv[1]);
    Clock<137> clock(offsets,3261,8161);
    auto sample=[&](int frame){
        Cue cue=clock.sample(8161+frame);
        cue.held=cue.drawing==3332 || cue.drawing==3396;
        return cue;
    };
    std::string mode=argv[2];
    if(mode=="test"){
        Player continuous(360);
        std::vector<unsigned char> previous(488*360*4);
        int repeated=0;
        for(int i=0;i<340;++i){
            auto cue=sample(i);
            auto data=continuous.draw(cue).data();
            if(i%24==0 || i==179 || i==180 || i==181 || i==339){
                Player cold(360);
                if(std::memcmp(data,cold.draw(cue).data(),previous.size()))
                    throw std::runtime_error("Restart moved the pose at "+std::to_string(i));
            }
            if(i>=220 && i<240){
                for(size_t p=0;p<previous.size();p+=4)
                    if(data[p]||data[p+1]||data[p+2])throw std::runtime_error("Light during blackout");
            }
            if(i>0){
                bool same=std::memcmp(data,previous.data(),previous.size())==0;
                if(same)++repeated;
                if(!same && ((i>=41&&i<80&&i%5!=0)||(i>=151&&i<=160)||
                             (i>=221&&i<=239)||(i>=276&&i<=300)))
                    throw std::runtime_error("Moved a held exposure at "+std::to_string(i));
                if(same && ((i>40&&i<=80&&i%5==0)||i==180||i==220||i==240||i==302))
                    throw std::runtime_error("Event lost at "+std::to_string(i));
            }
            std::memcpy(previous.data(),data,previous.size());
        }
        std::cout<<"340 local frames, "<<repeated<<" repeated samples, restart and hold checks passed\n";
        return 0;
    }
    if(argc<5)throw std::invalid_argument("Supply an output directory and height");
    Layers l;
    l.flat=mode!="lit"&&mode!="stage";
    l.set=mode=="lit"||mode=="flat"||mode=="stage";
    l.thrower=mode=="thrower"||(l.set&&mode!="stage");
    l.owl=mode=="owl"||(l.set&&mode!="stage");
    l.feathers=mode=="feathers"||(l.set&&mode!="stage");
    l.skull=mode=="skull"||(l.set&&mode!="stage");
    if(!l.set&&!l.thrower&&!l.owl&&!l.skull&&!l.feathers)
        throw std::invalid_argument("Unknown inspection layer");
    Player player(std::stoi(argv[4]),l);
    int start=argc==6?std::stoi(argv[5]):0,end=argc==6?start+1:340;
    for(int i=start;i<end;++i){
        auto& page=player.draw(sample(i));
        auto name=std::string(argv[3])+"/"+mode+"-"+std::to_string(i)+".png";
        if(std::ifstream(name).good()||cairo_surface_write_to_png(page.surface,name.c_str())!=CAIRO_STATUS_SUCCESS)
            throw std::runtime_error("Cannot save new picture "+name);
    }
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
