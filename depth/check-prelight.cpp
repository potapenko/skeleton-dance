// Inspect a cast and its actual depth set before the night palette.
// The private calibration and the global clock come from the same build.
#include "clock.hpp"
#include "press.hpp"
#include "exposure_table.hpp"
#include "program.hpp"
#include <charconv>
#include <cstring>
#include <unistd.h>

namespace {
int position(const char* word){
    const auto end=word+std::strlen(word);
    int value{};
    auto parsed=std::from_chars(word,end,value);
    if(parsed.ec!=std::errc()||parsed.ptr!=end)
        throw std::invalid_argument("Expected a film position");
    return value;
}
}

int main(int argc,char** argv) try {
    static_assert(PLAYPHRASEME_WINDOW>=7 && PLAYPHRASEME_WINDOW<=9);
    if(argc!=4 || isatty(fileno(stdout)))
        throw std::invalid_argument("check-prelight FIRST STOP SIGNAL > planes.yuv");
    const int first=position(argv[1]),stop=position(argv[2]);
    if(first<sheet::window.begin || stop>sheet::window.end || first>=stop || stop-first>24)
        throw std::out_of_range("Invalid exposure interval");
    assignment::Stage stage(sheet::height);
    playphraseme::Press<sheet::width,sheet::height> press(argv[3]);
    for(int n=first;n<stop;++n){
        auto cue=sheet::clock.sample(n);
        cue.held=std::binary_search(sheet::hold.begin(),sheet::hold.end(),cue.drawing);
        press.send(stage.draw(cue));
    }
    press.finish();
    return 0;
} catch(const std::exception& e){
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
