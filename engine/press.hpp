#pragma once
// Stage 4:2:0 as a separate step so the drawing buffers and the
// single-threaded encoder are never resident together.
#include "scene.hpp"
extern "C" {
#include <libswscale/swscale.h>
}
#include <cstdio>
#include <memory>

namespace playphraseme {
template<int W,int H> class Press {
    static_assert(W%122==0 && H%90==0);
    static constexpr int dx=W/122,dy=H/90;
    using Converter=std::unique_ptr<SwsContext,decltype(&sws_freeContext)>;
    Converter converter;
    std::unique_ptr<FILE,decltype(&std::fclose)> reference;
    std::vector<uint8_t> planes;
public:
    explicit Press(const char* name)
        :converter(sws_getContext(W,H,AV_PIX_FMT_BGR0,W,H,AV_PIX_FMT_YUV420P,
                   SWS_LANCZOS|SWS_ACCURATE_RND,nullptr,nullptr,nullptr),sws_freeContext),
         reference(std::fopen(name,"wbx"),std::fclose),planes(W*H*3/2) {
        auto m=sws_getCoefficients(SWS_CS_ITU709);
        if(!converter||sws_setColorspaceDetails(converter.get(),m,1,m,0,0,65536,65536)<0)
            throw std::runtime_error("Rec. 709 conversion failed");
        if(!reference)throw std::runtime_error("Select a new reference filename");
    }
    void send(Sheet& frame) {
        if(frame.width!=W||frame.height!=H)throw std::runtime_error("Wrong print grid");
        uint8_t* dst[]={planes.data(),planes.data()+W*H,planes.data()+W*H*5/4,nullptr};
        int inputStride[]={4*W,0,0,0},outputStride[]={W,W/2,W/2,0};
        const uint8_t* src[]={frame.data(),nullptr,nullptr,nullptr};
        if(sws_scale(converter.get(),src,inputStride,0,H,dst,outputStride)!=H)
            throw std::runtime_error("Short colour plane");
        if(std::fwrite(planes.data(),1,planes.size(),stdout)!=planes.size())
            throw std::runtime_error("Short YUV write");
        for(int y=0;y<H;y+=dy){
            std::array<uint8_t,122> row{};
            for(int x=0;x<W;x+=dx){
                unsigned sum=0;
                for(int j=0;j<dy;++j)for(int i=0;i<dx;++i)sum+=planes[(y+j)*W+x+i];
                row[x/dx]=(sum+dx*dy/2)/(dx*dy);
            }
            if(std::fwrite(row.data(),1,row.size(),reference.get())!=row.size())
                throw std::runtime_error("Reference write failed");
        }
    }
    void finish(){
        if(std::fflush(reference.get())!=0||std::fflush(stdout)!=0)
            throw std::runtime_error("Incomplete output stream");
    }
};
} // namespace playphraseme
