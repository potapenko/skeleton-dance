// Compile with the assignment's directory and private exposure table on the
// include path. Every launch begins cold, including the first in-between.
#include "clock.hpp"
#include "press.hpp"
#include "exposure_table.hpp"
#include "program.hpp"
#include <charconv>
#include <cstring>
#include <unistd.h>
namespace {
int read_number(const char* s) {
    const char* end=s+std::strlen(s);
    int v=0;
    auto result=std::from_chars(s,end,v);
    if(result.ec!=std::errc()||result.ptr!=end||v<0)
        throw std::invalid_argument("Expected a frame number");
    return v;
}
}
int main(int argc,char** argv) try {
    if(argc!=4||isatty(fileno(stdout)))
        throw std::invalid_argument("projector FIRST STOP NEW.y > planes.yuv");
    int first=read_number(argv[1]),stop=read_number(argv[2]);
    if(first<sheet::window.begin||stop>sheet::window.end||first>=stop)
        throw std::out_of_range("Outside assignment");
    playphraseme::Press<sheet::width,sheet::height> print(argv[3]);
    assignment::Player stage(sheet::height);
    for(int n=first;n<stop;++n){
        auto sample=sheet::clock.sample(n);
        sample.held=std::binary_search(sheet::hold.begin(),sheet::hold.end(),sample.drawing);
        print.send(stage.draw(sample));
    }
    print.finish();
    return 0;
} catch(const std::exception& e){
    std::fprintf(stderr,"%s\n",e.what());return 1;
}
