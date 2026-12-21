// Check the layers separately. A duplicated strip can have the same
// silhouette in their union and still pick up a second line of rim light.
#include "score.hpp"
#include <iostream>

int main() try {
    const dare::Score score;
    int overlap=0;
    for(int drawing=1739;drawing<1839;++drawing){
        const auto& pose=score[drawing];
        const auto& rail=pose.nose;
        if(rail.size()<2)throw std::runtime_error("Missing stretched nose");
        for(auto p:pose.cast[1].coat){
            // Allow the interlock at the cuff, and the ear under the hand.
            if(p.x>=rail.back().centre.x-1.05||p.x<=rail.front().centre.x)continue;
            auto b=std::lower_bound(rail.begin(),rail.end(),p.x,
                [](const dare::Section& s,double x){return s.centre.x<x;});
            const auto& a=b[-1];
            double t=(p.x-a.centre.x)/(b->centre.x-a.centre.x);
            double bottom=dare::lerp(a.centre.y+a.halfWidth,b->centre.y+b->halfWidth,t);
            if(p.y<bottom+1.8){
                std::cerr<<"Right paw carries a second nose edge on "<<drawing<<"\n";
                ++overlap;
                break;
            }
        }
    }
    if(overlap)return 1;
    std::cout<<"All 100 linked drawings keep the nose on the left layer.\n";
    return 0;
} catch(const std::exception& e){
    std::cerr<<e.what()<<"\n";
    return 2;
}
