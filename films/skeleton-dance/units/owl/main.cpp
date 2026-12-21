// Minimal player for the worked example. Write raw BGR0 or a new PNG.
#include "program.hpp"
#include <cstdio>
#include <string>
#include <unistd.h>
int main(int argc,char** argv) try {
    owl::Direction options;
    int h=720,n=0,count=-1;
    std::string file;
    for(int i=1;i<argc;++i){
        const std::string key=argv[i];
        if(key=="--flat")options.flat=true;
        else if(key=="--no-inertia")options.dynamics=false;
        else if(key=="--no-perch")options.perch=false;
        else if(key=="--no-glints")options.glints=false;
        else if(key=="--set"){options.bird=false;options.eyes=false;}
        else{
            if(++i==argc)throw std::runtime_error("Expected value after flag");
            if(key=="--start")n=std::stoi(argv[i]);
            else if(key=="--count")count=std::stoi(argv[i]);
            else if(key=="--height")h=std::stoi(argv[i]);
            else if(key=="--png")file=argv[i];
            else throw std::runtime_error("Unexpected option");
        }
    }
    if(count==-1)count=file.empty()?owl::frames-n:1;
    if(n<0||n>=owl::frames||count<=0||count>owl::frames-n||h<360||h>2160||h%90)
        throw std::runtime_error("Invalid projection window");
    owl::Scene scene(h,options);
    if(!file.empty()){
        if(count!=1||file.size()<5||file.substr(file.size()-4)!=".png")
            throw std::runtime_error("Choose a new PNG for one still");
        auto f=std::fopen(file.c_str(),"wbx");
        if(!f)throw std::runtime_error("Use a new file");
        auto send=[](void* p,const unsigned char* bytes,unsigned k){
            return std::fwrite(bytes,1,k,static_cast<FILE*>(p))==k?CAIRO_STATUS_SUCCESS:CAIRO_STATUS_WRITE_ERROR;
        };
        auto status=cairo_surface_write_to_png_stream(scene.draw(n).surface,send,f);
        return std::fclose(f)!=0||status!=CAIRO_STATUS_SUCCESS;
    }
    if(isatty(fileno(stdout)))throw std::runtime_error("Pipe the drawing into a file");
    for(int j=n;j<n+count;++j){
        auto& v=scene.draw(j);
        size_t bytes=size_t(v.width)*h*4;
        if(std::fwrite(v.data(),1,bytes,stdout)!=bytes)throw std::runtime_error("Incomplete picture");
    }
    return std::fflush(stdout)!=0;
} catch(const std::exception& ex){std::fprintf(stderr,"%s\n",ex.what());return 1;}
