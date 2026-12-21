#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"
#include <array>
#include <memory>
#include <sstream>
#include <string>

extern "C" {
#include <libavutil/mem.h>
#include <libavutil/sha.h>
}

namespace playphraseme::howl {

// Measurements are private. The local header contains the control polygons,
// aperture poles and calibration values, without pictures or image samples.
#include <w06-curves.hpp>
inline void checkCurves() {
    constexpr char expected[] =
        "688ba1e8446901b99c14bd165ea768dbf979be2868b5229ee4f52c6d38645545";
    std::unique_ptr<AVSHA, decltype(&av_free)> hash(av_sha_alloc(), &av_free);
    if (!hash || av_sha_init(hash.get(), 256)) throw std::runtime_error("SHA-256 unavailable");
    av_sha_update(hash.get(), reinterpret_cast<const uint8_t*>(w06Curves), sizeof(w06Curves)-1);
    uint8_t digest[32];
    av_sha_final(hash.get(), digest);
    constexpr char digit[] = "0123456789abcdef";
    for (int i=0; i<32; ++i) {
        if (digit[digest[i]>>4]!=expected[i*2] || digit[digest[i]&15]!=expected[i*2+1])
            throw std::runtime_error("Restore the matching private w06 measurements");
    }
}

enum Edge {
    Back, Head, Bridge, Muzzle, Lip, Chin, OuterEar, InnerEar,
    Foreleg, Forepaw, ForelegBack, Belly, Stifle, Hock, Hindpaw, Thigh,
    TailBelow, TailAbove, FrontSlit, FrontReturn, HindSlit, HindReturn,
    Fold, FoldReturn, EarSlit, EarReturn, EdgeCount
};

struct Cubic {
    Point start, first, last, end;
    double a, b;
    Point at(double t) const {
        const double u=(t-a)/(b-a), v=1.-u;
        return start*(v*v*v)+first*(3*v*v*u)+last*(3*v*u*u)+end*(u*u*u);
    }
    Point tangent(double t) const {
        const double u=(t-a)/(b-a), v=1.-u;
        return ((first-start)*(v*v)+(last-first)*(2*u*v)+(end-last)*(u*u))*(3./(b-a));
    }
};
using Rail = std::vector<Cubic>;

struct Eye {
    Point top, bottom;
    double right, left, position, offset, along, across, light;
};

struct Pose {
    int drawing;
    std::array<Rail,EdgeCount> contour;
    Eye near, far;
};

struct Score {
    std::array<Pose,32> poses;
    Score() {
        checkCurves();
        std::istringstream input(w06Curves);
        auto expect=[&](const char* name) {
            std::string label;
            if (!(input>>label) || label!=name) throw std::runtime_error("Invalid howl control");
        };
        auto point=[&]() {
            Point p{};
            input>>p.x>>p.y;
            return p;
        };
        auto eye=[&](const char* name) {
            expect(name);
            Eye p{};
            p.top=point();
            p.bottom=point();
            input>>p.right>>p.left>>p.position>>p.offset>>p.along>>p.across>>p.light;
            return p;
        };
        expect("howl-1");
        for (auto& pose:poses) {
            expect("dog");
            input>>pose.drawing;
            int i=0;
            for (const char* name:{
                    "back","head","bridge","muzzle","lip","chin","outer-ear","inner-ear",
                    "foreleg","forepaw","foreleg-back","belly","stifle","hock","hindpaw","thigh",
                    "tail-below","tail-above","between-forelegs-right","between-forelegs-left",
                    "between-hocks-right","between-hocks-left","tail-fold-right","tail-fold-left",
                    "between-ears-right","between-ears-left"}) {
                expect(name);
                int count=0;
                input>>count;
                auto& rail=pose.contour[i++];
                Point start=point();
                double a=0.;
                for (int j=0; j<count; ++j) {
                    double b=0.;
                    input>>b;
                    Cubic curve{start,point(),point(),point(),a,b};
                    if (!input || a>=b) throw std::runtime_error("Invalid howl rail");
                    rail.push_back(curve);
                    a=b;
                    start=curve.end;
                }
                if (a!=1.) throw std::runtime_error("Incomplete howl rail");
            }
            pose.near=eye("near");
            pose.far=eye("other");
        }
        // The tail is pressed against the bank at full inflation. A short
        // triangular daylight slit still projects behind the folded heel.
        // The sole itself continues below the edge of the foreground.
        auto& belly=poses[8].contour;
        auto& leg=belly[Thigh].back();
        auto& underside=belly[TailBelow].front();
        leg.first={116.,326.};
        leg.last={117.,322.};
        leg.end=underside.start={116.5,318.6};
        underside.first={112.6,321.3};
        underside.last={104.6,323.2};
    }

    const Pose& at(int d) const {
        // The set moves on ones through the long waits. The dog works on
        // twos until he reaches full extension, then on four cycling ones.
        if (d<1438 || d>1589) throw std::out_of_range("Outside the howl");
        if (d<1448) return poses[0];
        if (d<1462) return poses[1+(d-1448)/2];
        if (d<1472) return poses[8];
        if (d<1502) return poses[9+(d-1472)/2];
        if (d<1583) return poses[24+(d-1502)%4];
        return poses[28+(d-1583)/2];
    }
};

struct Step {
    const Pose &from, &to;
    double phase;
    Step(const Score& score,const Cue& cue):
        from(score.at(cue.drawing)),to(score.at(std::min(1589,cue.drawing+1))),
        phase(&from==&to ? 0. : cue.phase()) {}

    // The action starts at the chest. Each joint inherits its parent's
    // displacement at the root. The loose extremities finish catching up
    // within the measured interval. A held exposure contributes no drift.
    double fraction(Edge joint) const {
        const double t=phase;
        const bool sustained=from.drawing>=1502 && from.drawing<=1505;
        double lag=0.;
        if (joint==Lip || joint==Chin) lag=.17;
        if (joint==OuterEar || joint==InnerEar || joint>=EarSlit) lag=.24;
        if (joint==TailBelow || joint==TailAbove || joint==Fold || joint==FoldReturn) lag=.31;
        if (joint==Hock || joint==Stifle) lag=.12;
        return lerp(ease(t),t,sustained?.84:.57)-lag*t*(1.-t);
    }

    // Repartition the two cubic rails at their combined knots. Moving just
    // the control points of unlike curves would slide the tips along the
    // outline. The two end weights agree with the adjacent joints.
    void trace(Brush& pen, Edge edge, Edge next, bool begin=false) const {
        const auto& p=from.contour[edge];
        const auto& q=to.contour[edge];
        if (begin) pen.m(mix(p.front().start,q.front().start,fraction(edge)));
        if (phase==0) {
            for (const auto& c:p) pen.b(c.first,c.last,c.end);
            return;
        }
        double t=0;
        size_t i=0,j=0;
        while (t<1.) {
            const auto& a=p[i];
            const auto& b=q[j];
            double end=std::min(a.b,b.b);
            auto value=[&](double u) {
                double w=lerp(fraction(edge),fraction(next),ease(u));
                return mix(a.at(u),b.at(u),w);
            };
            auto handle=[&](double u) {
                double w=lerp(fraction(edge),fraction(next),ease(u));
                double dw=(fraction(next)-fraction(edge))*6*u*(1-u);
                return (mix(a.tangent(u),b.tangent(u),w)+(b.at(u)-a.at(u))*dw)*((end-t)/3.);
            };
            pen.b(value(t)+handle(t),value(end)-handle(end),value(end));
            if (a.b==end) ++i;
            if (b.b==end) ++j;
            t=end;
        }
    }
};
} // namespace playphraseme::howl
