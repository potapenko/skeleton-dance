#pragma once

#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

namespace over_the_head {

using playphraseme::Cue;
using playphraseme::Point;
using playphraseme::Sheet;

struct Knot {
    int16_t x, y, beforeX, beforeY, afterX, afterY;

    Point pose(double u) const {
        // Displacements are relative to this photographed pose. Use the
        // incoming or outgoing tangent on its own side of an occlusion.
        double f = std::abs(u);
        return {(x + f * (u < 0 ? beforeX : afterX)) / 64.,
                (y + f * (u < 0 ? beforeY : afterY)) / 64.};
    }
};

struct Contour {
    int material;
    int subject;
    std::vector<Knot> knots;
};

class Score {
    static constexpr int first=4594, limit=4874; // Includes one look-ahead.
    static constexpr uint64_t digest=0xc181d0e09e47a2dbULL;
    std::ifstream book;
    std::array<uint32_t,limit-first+2> offset{};
    int openPage=-1;
    std::vector<Contour> curves;

    template<class T> void read(T& value) {
        if (!book.read(reinterpret_cast<char*>(&value),sizeof value))
            throw std::runtime_error("Incomplete w19 control");
    }

public:
    Score() {
        static_assert(sizeof(Knot)==12);
        const char* root=std::getenv("WORK");
        if (!root) throw std::runtime_error("Missing WORK for w19");
        book.open(std::string(root)+"/w19-study/bows-31.bin",std::ios::binary);
        if (!book) throw std::runtime_error("Prepare the w19 curves first");
        // Verify before reading any counts. Keep only the current pose
        // in memory, including at a cold start inside an exposure.
        std::array<char,65536> buffer;
        uint64_t h=14695981039346656037ULL;
        while (book.read(buffer.data(),buffer.size()) || book.gcount())
            for (std::streamsize j=0;j<book.gcount();++j)
                h=(h^static_cast<uint8_t>(buffer[j]))*1099511628211ULL;
        if (!book.eof() || h!=digest) throw std::runtime_error("Changed w19 study");
        book.clear();
        book.seekg(0);
        char magic[8];
        read(magic);
        read(offset);
        if (std::memcmp(magic,"ARCLIFT1",8) || offset.front()!=0)
            throw std::runtime_error("Unknown w19 edition");
    }

    const std::vector<Contour>& page(int n) {
        if(n<first || n>limit) throw std::out_of_range("Outside w19");
        if(n!=openPage) {
            book.seekg(8+sizeof offset+offset[n-first]);
            uint32_t id;
            uint16_t size;
            read(id);
            read(size);
            if(int(id)!=n || !size) throw std::runtime_error("Disordered w19 page");
            curves.clear();
            curves.reserve(size);
            for (unsigned i=0;i<size;++i) {
                uint8_t which,actor;
                uint16_t length;
                read(which);read(actor);read(length);
                if (which>1 || actor>4 || length<3) throw std::runtime_error("Invalid contour");
                curves.push_back({int(which),int(actor),std::vector<Knot>(length)});
                if(!book.read(reinterpret_cast<char*>(curves.back().knots.data()),length*sizeof(Knot)))
                    throw std::runtime_error("Short contour");
            }
            if(book.tellg()!=std::streampos(8+sizeof offset+offset[n-first+1]))
                throw std::runtime_error("Lost w19 registration");
            openPage=n;
        }
        return curves;
    }
};

} // namespace over_the_head
