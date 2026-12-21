#pragma once
#include "../../engine/scene.hpp"
#include "../../engine/clock.hpp"

namespace cats {
using namespace playphraseme;
constexpr int frames=480, first=2110, firstSlot=5280;
// Consecutive PTS rounded onto the 60 Hz clock, relative to 88 seconds.
// The 193rd marker brackets frame 479. It is not an extra exposure.
constexpr std::array<int,193> anchors={
    0,3,5,8,10,13,15,18,20,23,25,28,30,33,35,38,40,43,45,48,
    50,53,55,58,60,63,65,68,70,73,75,78,80,83,85,88,90,93,95,98,
    100,103,105,108,110,113,115,118,120,123,125,128,130,133,135,138,140,143,145,148,
    150,153,155,158,160,163,165,168,170,173,175,178,180,183,185,188,190,193,195,198,
    200,203,206,208,210,213,216,218,221,223,225,228,231,233,236,238,241,243,246,248,
    251,253,256,258,261,263,266,268,271,273,276,278,281,283,286,288,291,293,296,298,
    301,303,306,308,311,313,316,318,321,323,326,328,331,333,336,338,341,343,346,348,
    351,353,356,358,361,363,366,368,371,373,376,378,381,383,386,388,391,393,396,398,
    401,403,406,408,411,413,416,418,421,423,426,428,431,433,436,438,441,443,446,448,
    451,453,456,458,461,463,466,468,471,473,476,478,481
};
inline constexpr Clock<anchors.size()> timing(anchors,first,firstSlot);
inline constexpr Interval windowFrames{firstSlot,firstSlot+frames};
inline Cue sample(int frame){return timing.sample(windowFrames.at(frame));}
inline double exposure(int frame){return sample(frame).pose();}
struct Style {
    bool flat=false, left=true, right=true, visitor=true;
    double lightX=443, lightY=73;
    Color sky=0x95699c;
    bool fromRight() const {return lightX>244;}
};
constexpr Color pen=0x0a0a22;
} // namespace cats
