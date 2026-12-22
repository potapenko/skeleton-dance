// Pipe one performer's monochrome coverage on the packet's clock to the
// attachment check. No stage or stored mattes, including on cold starts.
#include "quartet.hpp"
#include <iostream>

int main(int argc,char** argv) try {
    if(argc!=2)throw std::runtime_error("Expected a performer index");
    const int performer=std::stoi(argv[1]);
    if(performer<0||performer>=4)throw std::runtime_error("No such dancer");
    quartet::Book book;
    playphraseme::Sheet page(976,720);
    std::vector<unsigned char> plane(976*720);
    cairo_scale(page.ctx,2.,2.);
    int first=9142;
    for(int n=3653;n<3975;n++){
        int frame,drawing,stop;
        if(!(std::cin>>drawing>>frame>>stop)||drawing!=n||frame!=first||stop<=first||stop>9947)
            throw std::runtime_error("Unexpected exposure");
        for(int k=frame;k<stop;k++){
            playphraseme::Cue cue{k,n,k-frame,stop-frame,false};
            cairo_set_operator(page.ctx,CAIRO_OPERATOR_CLEAR);
            cairo_paint(page.ctx);
            cairo_set_operator(page.ctx,CAIRO_OPERATOR_OVER);
            quartet::paint(page.ctx,book,cue,1<<performer,true);
            auto pixels=page.data();
            for(size_t i=0;i<plane.size();++i)plane[i]=pixels[4*i+3];
            std::cout.write(reinterpret_cast<const char*>(plane.data()),plane.size());
            if(!std::cout)throw std::runtime_error("Broken coverage stream");
        }
        first=stop;
    }
    return first==9947?0:1;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
