#include "program.hpp"
#include <cstdio>

int main() try {
    percussion::Background a(360),b(360);
    auto& ref=a.draw({13486,5389,0,2,false});
    for(int n:{5389,5621,5622,5892,6697,6924,6925,7116}) {
        auto& next=b.draw({0,n,1,3,false});
        if(std::memcmp(ref.data(),next.data(),488*360*4)!=0)
            throw std::runtime_error("Static rib setting moved");
    }
    for(int n:{5388,5893,6696,7117}){
        bool refused=false;
        try{b.draw({0,n,0,3,false});}
        catch(const std::out_of_range&){refused=true;}
        if(!refused)throw std::runtime_error("The yard crossed a cut");
    }
    std::puts("One fixed yard across both returns. Checked both joins and adjacent cuts.");
    return 0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());return 1;
}
