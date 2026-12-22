// Compile this local inspection projector with Cairo, without the movie
// encoder. Arguments are HEIGHT VIEW MASK and a list of cues on stdin.
// The survey and all resulting drawings stay with the private print.
#include "program.hpp"
#include <iostream>
#include <map>
#include <string>

int main(int argc, char** argv) try {
    using namespace playphraseme;
    if (argc!=4) throw std::invalid_argument("study HEIGHT set|flat|lit|roles|plate|stroke|bone MASK");
    int height=std::stoi(argv[1]);
    std::string view=argv[2];
    unsigned mask=std::stoul(argv[3]);
    using View=quartet::Dancers::View;
    const std::map<std::string,View> styles={
        {"flat",View::flat},{"lit",View::lit},{"roles",View::roles},
        {"plate",View::plate},{"stroke",View::stroke},{"bone",View::bone}
    };
    if ((height!=360 && height!=720 && height!=2160) || mask>15 ||
            (view!="set" && !styles.count(view)))
        throw std::invalid_argument("Check projection settings");
    assignment::Player player(height);
    int globalFrame,drawing,step,interval;
    std::string path;
    while (std::cin>>globalFrame>>drawing>>step>>interval>>path) {
        if (globalFrame<10846 || globalFrame>=11496 || drawing<4334 ||
                drawing>=4594 || step<0 || step>=interval || interval>3)
            throw std::invalid_argument("Cue outside w18");
        Cue cue{globalFrame,drawing,step,interval,false};
        auto& sheet=player.picture;
        Layer state(sheet.ctx);
        if (view=="lit" && mask==15) {
            player.draw(cue);
        } else {
            cairo_scale(sheet.ctx,height/360.,height/360.);
            if (view=="set" || view=="lit") player.stage.paint(sheet.ctx,cue);
            else Brush(sheet.ctx).paint(0x737373);
            if (view!="set") player.dancers.paint(sheet.ctx,cue,styles.at(view),mask);
        }
        sheet.check();
        auto file=std::fopen(path.c_str(),"wbx");
        if (!file) throw std::runtime_error("Use fresh PNG paths");
        auto status=cairo_surface_write_to_png_stream(sheet.surface,
            [](void* f,const unsigned char* bytes,unsigned count) {
                return std::fwrite(bytes,1,count,static_cast<FILE*>(f))==count
                    ?CAIRO_STATUS_SUCCESS:CAIRO_STATUS_WRITE_ERROR;
            },file);
        if (std::fclose(file) || status) throw std::runtime_error("Incomplete drawing");
    }
    if (!std::cin.eof()) throw std::runtime_error("Read global drawing step interval path");
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
