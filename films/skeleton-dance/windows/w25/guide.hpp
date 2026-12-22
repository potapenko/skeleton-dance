#pragma once
#include <fstream>
#include <cstring>
#include "drawing.hpp"

namespace fiddle {
class Guide {
    std::map<int,std::map<int,std::vector<Point>>> data;
public:
    Guide(){
        const char* root=std::getenv("WORK");
        const char* path=std::getenv("PLAYPHRASEME_BOW");
        if(!root&&!path)throw std::runtime_error("Set WORK for bow controls");
        std::ifstream f(path?std::string(path):std::string(root)+"/w25-study/bow.bin",
                        std::ios::binary|std::ios::ate);
        auto length=f.tellg();
        if(!f||length<10||length>2000000)
            throw std::runtime_error("Missing or incomplete bow measurements");
        std::vector<unsigned char> chars(static_cast<size_t>(length));
        f.seekg(0);
        if(!f.read(reinterpret_cast<char*>(chars.data()),length))
            throw std::runtime_error("Cannot read bow measurements");
        uint64_t hash=14695981039346656037ULL;
        for(auto v:chars)hash=(hash^v)*1099511628211ULL;
        if(hash!=0xd204dc7496a3876eULL||std::memcmp(chars.data(),"BOWGUIDE",8)!=0)
            throw std::runtime_error("Not the measured bow");
        size_t j=8;
        auto u16=[&]{
            int low=chars.at(j++);return low+int(chars.at(j++))*256;
        };
        auto axis=[&]{return static_cast<int8_t>(chars.at(j++))/16.;};
        while(j<chars.size()){
            int n=u16(),id=u16(),size=u16();
            auto& v=data[n][id];
            for(int k=0;k<size;++k)v.push_back({axis(),axis()});
        }
    }
    void correct(Cel& cel,int i)const{
        auto& page=data.at(i);
        if(page.size()!=cel.parts.size())throw std::runtime_error("Part count changed");
        for(auto& [id,part]:cel.parts){
            auto& offsets=page.at(id);
            if(part.v.size()!=offsets.size())throw std::runtime_error("Curve count changed");
            for(size_t j=0;j<part.v.size();++j)part.v[j]=part.v[j]+offsets[j];
        }
    }
};
} // namespace fiddle
