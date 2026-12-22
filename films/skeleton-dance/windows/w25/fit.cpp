// Private measurement instrument. Its only inputs are program geometry
// and drawing numbers. The camera samples stay in the offline fitter.
#include "poses.hpp"
#include <iostream>
#include <iomanip>

int main(int argc,char** argv) try {
    using namespace fiddle;
    if(argc!=2)return 2;
    std::string mode=argv[1];
    if(mode=="knots"){
        std::cout<<std::setprecision(10);
        for(int n=6277;n<6517;++n){
            int i=key(n);
            std::cout<<n<<" "<<i<<"\n";
            if(i!=n)continue;
            Cel cel=pose(i);
            for(auto& [id,p]:cel.parts){
                std::cout<<-id;
                for(auto q:p.v)std::cout<<" "<<q.x<<" "<<q.y;
                std::cout<<"\n";
            }
        }
    }else if(mode=="draw"){
        Sheet page(976,720);
        cairo_scale(page.ctx,2.,2.);
        int i;
        while(std::cin>>i){
            if(i<6277||i>6516)throw std::invalid_argument("Wrong measurement interval");
            Cel cel=pose(i);
            Brush b(page.ctx);
            b.paint(0x808080);
            std::vector<Part> parts;
            for(auto& entry:cel.parts)parts.push_back(entry.second);
            order(parts);
            for(auto& p:parts)flat(b,p);
            if(std::fwrite(page.data(),4,976*720,stdout)!=976*720)return 3;
            std::fflush(stdout);
        }
    }else return 2;
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
