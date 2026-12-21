#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>

namespace playphraseme {

struct Cue {
    int globalFrame;    // Always on the film clock, even inside a short proof.
    int drawing;        // The original exposure to the left of the sample.
    int step;
    int interval;
    bool held;
    double phase() const { return held ? 0. : double(step)/interval; }
    double pose() const { return drawing+phase(); }
};

struct Interval {
    int begin, end;
    int at(int local) const {
        if(begin<0||local<0||end<=begin||local>=end-begin)
            throw std::out_of_range("Frame outside the assigned interval");
        return begin+local;
    }
    int size() const {return end-begin;}
};

// The last anchor is a look-ahead boundary. A render window is independent
// of pose interpolation. Starting at an internal frame must never reset it.
template<std::size_t N>
class Clock {
    static_assert(N>1);
    const std::array<int,N>& offsets;
    int firstDrawing;
    int origin;
public:
    constexpr Clock(const std::array<int,N>& table,int first,int slot)
        :offsets(table),firstDrawing(first),origin(slot) {
        if(table[0]!=0||first<0||slot<0)throw std::invalid_argument("Clock origin");
        for(std::size_t j=1;j<N;++j)
            if(table[j]<=table[j-1])throw std::invalid_argument("Unordered exposure sheet");
    }
    Clock(std::array<int,N>&&,int,int)=delete;
    Cue sample(int globalFrame,bool hold=false) const {
        if(globalFrame<origin||globalFrame-origin>=offsets.back())
            throw std::out_of_range("Exposure outside the clock");
        int local=globalFrame-origin;
        auto it=std::upper_bound(offsets.begin(),offsets.end(),local);
        return {globalFrame,firstDrawing+int(it-offsets.begin())-1,local-it[-1],
                *it-it[-1],hold};
    }
};
} // namespace playphraseme
