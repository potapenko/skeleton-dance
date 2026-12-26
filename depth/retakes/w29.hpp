#pragma once
#include "cropped-path.hpp"
#include "rib-shadow.hpp"
#include "shared-step.hpp"
#include "../../films/skeleton-dance/windows/w29/book.hpp"
#include "../../films/skeleton-dance/windows/w29/handoff.hpp"

namespace runhome {
struct HeldChest : Handoff {
    using Handoff::Handoff;
    void stack(const Lines& body){
        relief::ribShadow(*this,7588,[](Point p){return p;},outline());
        relief::StepPaths loops;
        for(const auto& curve:body)loops.push_back(curve.knots);
        relief::sharedStep(loops);
        Lines corrected;
        for(auto& loop:loops)
            if(!loop.empty())corrected.push_back({0,false,std::move(loop)});
        Handoff::stack(corrected);
    }
};

// An exact half-step has two equally close outlines. For a head
// returning from outside the picture, approach from the side with
// both temples visible. Reverse the neighbouring controls as well,
// so the midpoint and the derivative of the trajectory are the same.
struct Pages {
    const Book& score;
    int between=-1;
    int paper(int n)const{return between<0?n:2*between+1-n;}
    const Pose& pose(int n)const{return score.pose(paper(n));}
    const Exposure& exposure(int n)const{return score.exposure(paper(n));}
};
} // namespace runhome
#define Book Pages
#include "../../films/skeleton-dance/windows/w29/motion.hpp"
#undef Book

namespace runhome {
// Book checks the RUNHOME4 signature before this code runs.
// Its paths have stable numbers in each drawing. A single outside path
// can carry a shin, an ankle and part of a foot. Edit its returning edge
// in place and keep its untouched end, including the joint on the next
// limb. Small false islands and their holes have to leave together.
//
// Work in the drawing's own coordinates. Cast still applies the measured
// offsets, joint deformation, outside pen, inner light and ivory wash.
class Gallop {
    Pose& pose;
    Lines& bones;
    struct Station { double x,y,r; };
    void lift(std::initializer_list<int> parts){
        for(int part:parts){
            auto i=static_cast<size_t>(part);
            bones.at(i).knots.clear();
            while(++i<bones.size() && bones[i].hole)bones[i].knots.clear();
        }
    }
    void mend(int part,int first,int stop,std::initializer_list<Point> edge){
        auto& knots=bones.at(part).knots;
        if(first<0||stop<first||size_t(stop)>knots.size())
            throw std::out_of_range("Unregistered foot contour");
        knots.erase(knots.begin()+first,knots.begin()+stop);
        knots.insert(knots.begin()+first,edge);
    }
    // Leave the underlying grass visible outside a replaced edge. Keep
    // broad interior ink and any outline continuing out of this region.
    void clearInk(double l,double t,double r,double b){
        bool remove=false;
        for(auto& line:pose.ink){
            auto& knots=line.knots;
            if(!line.hole){
                remove=std::all_of(knots.begin(),knots.end(),[=](Point p){
                    return p.x>=l && p.x<=r && p.y>=t && p.y<=b;
                });
            }
            if(remove)knots.clear();
        }
    }
    void joint(std::initializer_list<Point> line){
        bones.push_back({0,false,line});
    }
    // A measured taper with three stations in the 488 by 360 gate.
    // Each radius measures the half-width of the light inside the pen.
    void taper(Station a,Station m,Station b){
        Point p{a.x,a.y},q{b.x,b.y};
        Point h=Point{m.x,m.y}*2.-(p+q)*.5;
        constexpr int steps=10;
        std::vector<Point> points(steps*2+4);
        for(int i=0;i<=steps;++i){
            double t=double(i)/steps,u=1.-t;
            Point v=(h-p)*u+(q-h)*t;
            Point n=normal(v);
            Point c=p*(u*u)+h*(2*u*t)+q*(t*t);
            double radius=a.r*u*u+(4.*m.r-a.r-b.r)*u*t+b.r*t*t;
            points[i]=c+n*radius;
            points[steps*2+2-i]=c-n*radius;
            if(!i)points.back()=p+Point{-n.y,n.x}*(a.r*.65);
            if(i==steps)points[steps+1]=q+Point{n.y,-n.x}*(b.r*.82);
        }
        bones.push_back({0,false,std::move(points)});
    }
    void firstStride(){
        // 7497. The extended foot swings above a separate planted one.
        // Its lower edge catches more light than the turning tip.
        clearInk(90,258,216,338);
        lift({2,9,10,14,15,16,17,18,19,20,21,22,23,24,25,26,29,30,31,32,
              34,38,40,42,43,44,47,48,53,54});
        taper({169.4,309.2,1.05},{149,305.35,.65},{127.1,299,.49});
        taper({169.9,312.45,1.2},{152.6,310.2,1.31},{131.3,301.8,.56});
        joint({{171,309.2},{175,308.6},{177.9,309.1},{178.1,312.3},
               {176.7,314.2},{171.6,313.7}});
        clearInk(258,243,344,317);
        clearInk(334,286,437,338);
        taper({290.5,256.9,1.18},{277.2,258.5,1.08},{263.2,264.6,.54});
        taper({291,260.7,.9},{278.8,262,1.04},{267.4,265,.48});
        taper({321.8,298.9,1.2},{310.4,288.6,1.02},{296.7,280.5,.54});
        taper({319.3,303,1.37},{308.7,293.1,1.05},{299.8,284.6,.55});
        joint({{320.5,302.6},{323.3,300.4},{326.2,302.2},{328.8,305.7},
               {327.4,308.2},{324.3,307.6},{321,305.3}});
        taper({365.1,307.8,1.2},{352.6,300.4,1.1},{337.6,294.2,.54});
        taper({361.4,311.3,1.35},{349.6,303.8,1.16},{338.9,298.3,.58});
        mend(58,33,37,{{418.1,326.5},{420.5,327.7},{423.5,327.6},{424.1,326.3}});
        // Across the rear support the toes turn up only at the ends.
        taper({405.2,329,1.19},{392.5,330.25,.98},{379.3,332.5,.51});
        taper({405.7,332.4,1.21},{392,333.45,.89},{380.1,334,.56});
    }
    void passingHeel(){
        // 7498. The flat fan passes behind the downward ankle.
        // Leave the little gap between it and the rising foot.
        clearInk(56,235,158,283);
        clearInk(110,292,244,336);
        lift({0,2,4,6,8,9,11,18,22,25,26,30,31,32,33,34,35,36,
              37,38,42,43,44,45,47,48,49,50,51,54,55,56,57});
        taper({96.3,234.1,1.11},{89.8,239.8,.95},{83.8,245.3,.52});
        taper({96.2,248.4,1.25},{80.9,251.75,1.04},{62.9,259,.6});
        taper({95.6,254.1,1.3},{82.1,257.7,1.05},{65.8,260.97,.48});
        taper({95.6,250.99,.63},{81.2,254.65,.78},{70.7,258.7,.43});
        taper({129.6,260.9,.94},{115.8,268,1.01},{104.2,276.2,.53});
        taper({133,264.6,1.56},{121.2,272.3,1.26},{105.3,278.1,.61});
        mend(52,23,68,{{191.4,317.6},{191.6,320.8},{192.1,323}});
        taper({189.35,317.6,1.02},{174.7,314.7,1.08},{157.5,313.9,.57});
        taper({189.5,322.3,1.37},{175.6,318.9,1.14},{160.1,315.9,.66});
        // The long rear fan points forward. Its heel crosses the
        // upward pair. Stop the farther strokes at that crossing.
        clearInk(298,288,449,339);
        clearInk(235,247,330,282);
        mend(65,32,69,{{340.1,319.8},{337,318.9},{336.2,321.1},{336.9,322.8}});
        taper({335,317,1.02},{320.6,312,1.15},{304.1,307.7,.61});
        taper({334.2,321,1.2},{320.1,317.1,1.22},{306.4,310.15,.52});
        taper({387.4,320.8,1.43},{374.5,318.7,1.18},{358.4,318.2,.55});
        taper({387,325.3,1.3},{373.9,323.2,1.21},{359,319.8,.63});
        joint({{389.2,321.8},{392.4,322},{397.9,324.6},{397.5,327.5},
               {390.2,327.2},{388.6,325.2}});
        taper({427.1,319.2,1.04},{418,325.4,1.02},{406.5,330.7,.52});
        taper({431.7,322.2,1.48},{421.3,328.1,1.23},{407.1,332.7,.53});
    }
    void verticalShin(){
        // 7499. The front foot and the paired trailing toes first
        // part here. The two fine channels close again at the roots.
        clearInk(65,258,234,340);
        lift({1,7,21,32,38,41,42,45,49,50,55,57,58,61,64,66,69,72,73,
              74,77});
        taper({114.1,267.3,2.15},{103.7,268.2,1.41},{90,274.7,.6});
        taper({114.3,270.9,.92},{104,272.35,1.12},{96.7,277.2,.69});
        taper({86.5,284.8,.82},{80.6,287.1,.91},{76.2,288.4,.41});
        taper({82.6,281,.8},{78.7,283.7,1.02},{74.1,286.5,.49});
        taper({104.5,283.4,1.12},{90.4,277.5,1.03},{74.5,271.7,.52});
        taper({104.8,287.7,1.17},{91.9,281.5,1.09},{76.3,274.9,.58});
        joint({{106.2,284.3},{109.1,286.8},{109.6,290.1},{109,290.5},
               {107.4,290.6},{105.8,287.2}});
        taper({144.1,277.9,1.18},{137.2,281.2,1.3},{130.2,285.9,.76});
        taper({144.5,282.2,1.32},{134.7,288.3,1.2},{125.1,292.1,.66});
        mend(90,30,59,{{169,322.6},{168,324.4},{169.6,327.2},{173.3,327.8},{175.5,326}});
        taper({166.5,322.9,1.13},{151,322.35,1.12},{132.7,325.4,.57});
        taper({167.3,326.4,1.32},{151.1,326.15,1.14},{135,326.9,.55});
        taper({217.6,317.7,1.42},{204.5,321.7,1.05},{190.9,325,.56});
        taper({218.5,321.4,1.49},{207.6,324.8,1.22},{193.4,326.9,.65});
        joint({{219.2,316.6},{223.6,312.5},{229.3,309.5},{232.4,311.7},
               {230.9,315.2},{224.3,319.5},{220.6,321.2}});

        // Three tapered ends clear the leg in front of the low ribs.
        clearInk(226,260,365,340);
        lift({9,10,13,14,15,17,18,20,23,25,27,28,29,30,31,34,37,39,
              43,46,47,53,59,60,67,79,80});
        joint({{232.6,309.1},{234.1,307.6},{236.5,308.5},{235,313.4},
               {233.2,315.6},{232.9,312.3}});
        taper({244.7,289,.97},{240.3,303.3,.99},{233,320.3,.51});
        taper({248.5,287.3,1.2},{243.8,305.9,1.18},{235.1,322.3,.65});
        taper({252.65,288.8,.93},{248.7,304.2,.87},{238.3,321.1,.43});
        // The oblique shafts reappear between the long toes and the vertical heel.
        taper({254.7,289.9,.79},{258,291.8,.99},{261.9,294.7,.76});
        taper({254.6,293.8,.74},{257.1,295.5,1.08},{259.7,297.15,.93});
        // The curved blade meets a darker block before the ground.
        joint({{427.3,311.8},{431.4,306.8},{432.4,307.3},{431.7,309.5},
               {426.5,316.2},{425,316.2},{424.8,313.7}});
        clearInk(318,301,445,339);
        lift({2,3,4,5,11,12});
        taper({352.9,325.2,1.31},{342.3,326.9,1.29},{331.8,329.6,.64});
        taper({353.6,330.5,1.66},{342,330.9,1.36},{332.9,331.4,.62});
        joint({{355.1,325.7},{360.3,325.8},{363.9,328},{362.2,330.8},{355.9,331}});
        taper({416.6,319.1,1.45},{405.8,324.4,1.22},{390,327.8,.55});
        taper({418.2,323.4,1.59},{408.5,328.5,1.24},{394.3,329.8,.67});
    }
    void foldAtCrossing(){
        // 7500. The two fronts cross close to the ground, then part.
        clearInk(76,276,179,325);
        lift({7,15,21,22,23,26,35,53,69,70,72,75});
        mend(112,34,70,{{121.6,311.7},{120.4,313.4},{122.5,315.4},
                         {125,315.7}});
        lift({113});
        taper({120.2,310.5,1.12},{104.1,304.2,.99},{86.9,296.4,.61});
        taper({118.8,313.1,.96},{103,306.7,.85},{89.4,300.1,.45});
        taper({165.4,297.9,1.21},{149.5,302.8,1.28},{136.9,310,.62});
        taper({167.2,302.1,1.27},{154,306.6,1.15},{139.1,311.9,.56});

        // The diagonal fan ends just before the next pair. The
        // underlying ankle remains visible in the narrow opening.
        clearInk(190,257,244,332);
        lift({10,17,25,30,45,50,55,56,61});
        taper({199.45,296.8,.82},{196.7,312.7,.81},{193.55,324.5,.47});
        taper({202.7,294.9,1.38},{201.65,309.75,1.26},{196.5,322.7,.63});
        taper({206.1,294.4,.95},{206,307,1.02},{202.7,319,.49});
        taper({211.5,263.6,.78},{216.2,280.8,.87},{223.9,294.7,.54});
        taper({215.4,267.3,.9},{220,281.2,.85},{227.4,295.3,.55});
        lift({19,49});
        joint({{234.7,280.8},{238.6,279.8},{240,283.7},
               {238.4,287.2},{234.1,286.5}});
        taper({234.8,287.7,1.05},{231.5,301.4,1.2},{223.5,319,.68});
        taper({238.7,288.6,1.36},{236.7,302.3,1.38},{227,317.8,.62});

        // Two flat returns behind the planted shin. On the lower
        // pair preserve the ink at x271 between the two crests.
        clearInk(241,268,306,335);
        lift({4,5,9,12,14,16,18,27,28,32,34,36,37,38,39,67,77});
        mend(87,21,64,{{283,316.6},{281.3,318.8},{283,321.2}});
        lift({88,89});
        taper({276.1,316.2,1.11},{264.9,311.55,1.05},{249.8,306.1,.65});
        taper({275.2,319.1,1.01},{264.5,314.7,1.16},{253.2,309.9,.63});
        joint({{276.8,316.9},{280.5,317.4},{280.4,320.9},
               {279,322.1},{277,321.3},{276,320.5}});
        taper({276.6,293.7,1.17},{259.4,292.35,1.11},{244.4,294.7,.52});
        taper({276.3,297.8,1.21},{259.5,296.06,1.1},{248.7,296.1,.67});
        taper({276.3,301.1,.78},{269.7,300.2,.72},{262.6,299.9,.47});
        joint({{277.8,292.3},{280.6,292.7},{282.2,297.8},
               {281.6,299.6},{277.8,298.9}});
        joint({{289.2,291.7},{292,292.6},{293.5,295},{292.6,298.9},{289,299}});
        // A real interruption lies where the nearer diagonal toes
        // pass in front of the far shaft. Never extend through it.
        clearInk(307,261,450,338);
        lift({0,1,2,6,13,31,42,43,47,51,52,54,57,59,60,63,64,68,76,79,81});
        taper({410.4,264.6,.88},{401.1,275.5,.98},{396.7,288,.48});
        taper({415.9,265.2,1.12},{408.3,272.4,1.22},{400.2,284,.58});
        taper({428.1,306.35,1.12},{420.7,314.8,1.14},{412.9,326,.51});
        taper({431,307.65,1.13},{424.7,316.45,1.03},{415.3,325.6,.49});
        taper({382.25,320.4,1.04},{373.6,325,.96},{360.8,329.2,.61});
        taper({384.35,322.8,1.17},{375.6,327.6,1.1},{364,330.3,.52});
    }
    void doubleSupport(){
        // 7501. The long flat toes and the raised ones enclose a
        // triangular opening. Do not carry a grass crest across it.
        clearInk(85,292,158,338);
        lift({14,24,25,27,28,32});
        taper({137.3,321.7,1.24},{119,321.75,1.07},{99.4,324.15,.52});
        taper({136.6,326.3,1.17},{120,325.7,.98},{102.4,325.7,.54});
        joint({{138.8,321.8},{143.6,321.6},{147.1,323.8},
               {145.2,326.1},{138.2,327.1},{137.9,325.5}});
        taper({136.6,301.8,.96},{115,308.1,.98},{100.4,318.65,.52});
        taper({138,305.8,1.21},{121.4,310.25,1.11},{104.9,318.23,.53});
        // The middle ankle flexes behind the lifted horizontal foot.
        lift({11,21,38,48,56,57,65,67});
        mend(43,0,8,{{232.1,276.2},{224,275.2},{213,276.4},{204.7,277.4}});
        mend(43,56,61,{{216.1,279.3},{223.6,277.8},{231.6,277.6},{232,277.2}});
        taper({204.8,273,.77},{217.3,272.2,1.08},{230.1,271.6,.67});
        clearInk(160,287,215,338);
        taper({197.9,316.2,1.16},{183.4,321.85,1.02},{166.9,324.2,.66});
        taper({197,319.6,1.29},{184.4,324.9,.9},{171.8,325.25,.48});

        // The light on the oblique rear shin owns the crossing. Only
        // the two exposed ends of the far foot show on either side.
        clearInk(258,288,386,339);
        lift({0,1,3,4,7,8,9,10,17,18,19,20,23,26,30,34,44,76});
        mend(82,30,62,{{315.6,326.7},{317.2,328.9},{321,328.1}});
        taper({299.4,325.8,1.37},{286,325.35,.99},{274.3,327.2,.51});
        taper({299.6,329.2,1.22},{284.3,329,1.07},{271.8,329.5,.57});
        joint({{301.4,325.6},{305.4,325.7},{313.5,328.6},
               {315,330.1},{311,331.3},{301,329.9}});
        taper({293.9,310.5,.96},{280,314.8,.98},{264.9,323.1,.62});
        taper({294,313.8,1.02},{284.5,317.6,.97},{270,323.8,.52});
        taper({359.4,322.8,1.18},{344.8,324.8,.95},{327,329.4,.58});
        taper({361.7,326.4,1.34},{348.5,328.1,1.14},{329.4,331.1,.59});

        // The exposed ankle is cut in two by the sloping shin.
        joint({{309.4,302.1},{312,301.1},{314.6,303.9},{317.8,304.2},
               {319,305.9},{317,308.8},{314.7,308.6},{311.7,305.8}});
        joint({{318.8,330.6},{320.3,329.8},{324.3,328.6},{325.4,330.5},
               {323.9,331.7},{319.5,331.8}});
        // The raised tips lean away from one another. The shorter,
        // very thin return fades before the lowest point of its mate.
        clearInk(344,247,448,316);
        lift({33,35,36,40,41,51,52,53,55,62,69,71,73,75});
        taper({380.9,245.3,1.18},{371.6,251.8,1.19},{362.8,262.1,.66});
        taper({383.3,248.4,1.28},{375,255.7,1.27},{365.7,263.4,.7});
        taper({391.7,286.5,1.22},{385.8,298,1.17},{381.8,309,.52});
        taper({395.7,286,1.4},{391.7,298,1.3},{384.3,308.9,.7});
        mend(49,6,12,{{431,274.7},{433.1,274.2}});
        taper({432.1,275.8,.89},{433.15,289,.55},{432.6,301,.49});
    }
    void crossedHeels(){
        // 7502. Foreshortening brings the ends of the two front
        // fans very close. The low tips trail below the long blade.
        clearInk(108,263,241,336);
        clearInk(371,237,375,241);
        lift({3,6,9,10,11,12,17,21,23,32,34,41,46,47,49,56,60,62,65});
        joint({{150.3,307.6},{151,306.4},{152.5,306.3},{154.1,310.1},
               {152.1,310.6},{150.3,310.3}});
        taper({148.7,306.93,1.03},{135,316.51,.93},{118.3,323.4,.53});
        taper({149.2,311.7,.92},{135.3,320.64,1.03},{120.7,326,.63});
        taper({152.5,312.2,1.0},{145.4,318.6,1.1},{133.3,326.6,.61});
        taper({155.6,313.3,1.16},{148.7,320.65,.93},{138.4,327.4,.63});
        // The nearly horizontal sliver under the bent knee ends
        // behind the rising shin. Its far edge is much dimmer.
        taper({180,265.1,.95},{191.1,271.9,.81},{204.5,277.2,.7});
        taper({179.4,268.5,.58},{190.7,275.4,.71},{199.5,278.9,.58});
        taper({195.8,295.8,.99},{190.9,309,.93},{179.7,319.3,.53});
        taper({200.4,294.7,1.09},{194.5,308.2,1.02},{184.3,320.3,.52});
        taper({222.1,308.1,1.67},{209.8,319,1.32},{194.9,326.6,.64});
        taper({224.2,312.1,1.32},{214.1,321.4,1.36},{199.4,327.7,.62});

        joint({{221.9,306.1},{224,304.7},{226.8,305.6},{228.3,307.7},
               {225.9,310.9},{224,309.9},{223.3,307.3}});
        // The farther pair has already left the ground. Keep the
        // crossing of the planted ankle with the descending tips.
        clearInk(278,263,422,343);
        lift({0,1,2,7,8,13,19,26,27,28,35,39,52,54,63,66});
        taper({315.7,309.5,1.24},{305.8,316.8,1.23},{293.3,324.1,.73});
        taper({318.1,312,1.18},{308.8,319.4,1.28},{297.8,324.97,.53});
        taper({318.5,324.2,.91},{303,328.4,1.03},{289.4,330.95,.61});
        taper({317.7,329.9,1.74},{302.3,331.6,1.16},{291,332.8,.69});
        joint({{319.8,324.6},{323.9,322.7},{327.6,322.3},
               {327.8,326.1},{325.1,330.1},{319.7,331.4}});
        joint({{328.3,323.1},{335.2,320.6},{339,321.6},{338.4,325.2},{329.3,328.1}});
        taper({376.2,322.9,1.22},{367.7,327.1,1.43},{354.6,331,.66});
        taper({407.2,278.4,.98},{402.5,290.2,.82},{399.2,301,.44});
        taper({411,280.1,1.12},{406.6,290.6,.91},{401.4,299.1,.5});
    }
    void feetAboveGround(){
        // 7503. Both groups are airborne. Preserve the break where
        // the sloping foot hides the upright bones underneath it.
        clearInk(113,263,251,336);
        lift({0,1,2,4,6,7,8,11,13,14,15,19,22,23,24,25,26,27,28,
              29,30,32,35,36,40,41,42,45,49,52,53,57,60,62,
              67,69,70,74,75,77,78,82});
        taper({127.8,284.3,1.07},{137.8,289.4,1.1},{146.2,294.2,.44});
        taper({123.9,285.1,1.21},{132.3,291.3,1.24},{142.7,296.2,.51});
        taper({174.5,278.6,1.26},{160.7,284.4,1.09},{148.5,292.5,.6});
        taper({174.7,283,1.44},{159.2,289,1.22},{145.2,297.4,.65});
        taper({166.6,290.5,.74},{168,300,.92},{168.6,308.3,.67});
        taper({237.7,288.8,1.58},{228.5,302.8,1.15},{216.3,322.6,.61});
        taper({241.1,290.1,1.42},{232.1,305.9,.99},{219,322,.49});
        clearInk(277,244,422,336);
        mend(46,11,48,{{311.3,274.7},{310.2,276.2},{311.3,279.1}});
        taper({309.5,275.5,1.21},{296,284.1,1.15},{284.7,298.4,.54});
        taper({311.8,280.5,1.1},{300,288.2,.99},{287.1,300.3,.71});
        taper({330.6,314,1.35},{324.6,321.1,1.07},{314.8,327.1,.62});
        taper({335.5,315.6,1.51},{328.5,322.5,1.11},{318.8,328.1,.53});
        joint({{386.8,258.9},{392.6,258.3},{393.8,263.7},{388.2,265.4}});
        taper({372,296.9,.91},{371.3,309,.84},{369.1,320.8,.61});
        taper({377.5,296.9,1.2},{376.4,307.1,1.25},{371.7,320.8,.56});
    }
    void lastReach(){
        // 7504. The free foot brushes past two bent legs. The
        // shorter far toe disappears first behind the folded fan.
        clearInk(94,246,226,330);
        lift({1,2,3,4,5,6,8,9,19,20,22,23,27,31,34,35,51,55,
              56,58,59,62});
        taper({197.2,292.4,1.46},{186.5,301.7,1.26},{175.9,319.5,.62});
        taper({200.6,295.1,1.24},{188.6,305,.93},{178.6,320.5,.48});
        taper({201.7,299.7,1.19},{193.6,308.1,1.06},{183.4,319.9,.59});
        clearInk(243,266,412,328);
        mend(11,2,8,{{369.4,285.1},{365.9,286.7},{360.9,288.5},
                     {358.1,290.1},{362.1,289.6},{367,288.6}});
        taper({304.9,289.9,1.26},{298.8,299.4,1.14},{294.9,312.6,.57});
        taper({307.5,292.2,1.04},{302.3,300.1,.91},{297.5,311.9,.41});
        mend(68,34,71,{{396.4,314.8},{393.8,314.4},{390.1,316.2},
                       {390.5,318.3},{392.4,317.2},{394,317.7}});
        taper({392.2,312.6,1.22},{378.9,308.9,1.08},{364.4,306.5,.63});
        taper({388,317.3,1.13},{377,313.9,1.14},{365.5,309.8,.61});
    }
    void gather(){
        // 7566. The last stride changes into a crouch. The front
        // toes lift unevenly as their ankle folds back.
        clearInk(112,302,162,332);
        lift({3,8,13,21,23,29});
        taper({149.3,306.8,1.18},{139.8,318.6,1.02},{119.6,323,.69});
        taper({152.6,311.5,1.05},{145.2,321.5,1.1},{130.4,325.9,.75});

        clearInk(170,300,231,335);
        lift({15,17,19,20,25,26});
        mend(45,13,15,{{181.8,314.3},{178.7,318.4},{178.5,321.1},
                        {180.2,321.9},{181.8,319.5},{183.8,316.9}});
        mend(36,7,10,{{187,313.9},{184,317.8},{182.8,320.7},
                      {185.9,318.2},{189.6,313.5}});
        mend(37,8,9,{{191.4,311.1},{188.2,317.7},{192.3,314.8}});
        taper({212.9,315.4,.62},{200.1,319.7,.75},{184.3,324.7,.5});
        taper({222.3,315.8,1.57},{208.9,324.4,1.02},{192,328.7,.65});

        // Keep the descending foot in front of the shin. Both
        // grounded points are clear under the crossing at x304.
        clearInk(279,302,336,338);
        lift({0,1,4,5,7,14,18,22,24,28,31,33});
        joint({{316,302.4},{324.2,300.9},{325.1,303.3},{320,308},
               {315.6,307},{314.9,305}});
        taper({314.8,306.6,.86},{305,317.7,1.05},{295,322.7,.95});
        taper({318.6,308.7,1.01},{312.4,316.8,1.07},{303.4,322.5,.81});
        taper({327.2,324.4,1.45},{307.5,327.5,1.13},{287.7,333.6,.73});
        taper({327.4,327.9,1.21},{311,331.5,1.38},{297.4,334.4,.67});

        clearInk(344,314,383,337);
        lift({2,6,11,12});
        taper({375.9,321.4,1.05},{363.9,325.8,.78},{350.6,328.5,.61});
        taper({375,324.9,1.16},{365.1,329.6,1.03},{353.6,332.2,.54});
    }
    void turnUnder(){
        // 7567. The two diagonal toes kink and pass behind the
        // upright foot. Only a short sliver emerges below it.
        clearInk(115,273,156,320);
        lift({3,13,15});
        taper({134.5,282.4,1.13},{144.6,288.3,.96},{154.5,296.8,.62});
        taper({130.8,287.2,.96},{141.3,295.1,1.24},{150,300.9,.67});
        taper({152.8,299.2,.85},{151.4,307.8,.83},{148.6,316.7,.44});
        clearInk(177,235,224,253);
        lift({56,58});
        taper({196.1,244.8,.89},{207.7,245.2,1.24},{221.4,248.5,.69});

        // The left-facing heel is visible beyond a narrow fork,
        // but the farther, descending tip ends behind the front pair.
        clearInk(277,271,310,307);
        lift({23,28});
        taper({305.8,274.9,.76},{298.4,280.6,1.06},{289.5,289.4,.51});
        taper({307.1,280.7,1.18},{295.7,288.6,1.32},{284.5,297.1,.79});
        taper({308.8,283.6,.69},{300.7,291.1,.88},{290.4,300.2,.55});
        clearInk(305,306,344,337);
        lift({0,1,2});
        taper({327.5,313.8,.63},{320.6,321.9,.89},{312.5,326.3,.61});
        taper({335.8,315.1,1.43},{325.7,324.1,1.29},{313.1,329.2,.78});
        clearInk(355,288,386,324);
        lift({5,6,7,11});
        taper({383.2,290.1,1.16},{370.2,291.4,.99},{357.7,295.3,.66});
        taper({383.8,294.1,1.06},{373.3,295.6,.99},{361.5,296.8,.62});
        taper({373.9,298.7,.93},{372.3,307,.83},{369.4,317.5,.38});
        taper({377.3,298.6,.68},{375.8,305.5,.52},{373.9,311,.36});
    }
    void releaseFront(){
        // 7568. The vertical front foot clears the grass. Flecks
        // outside its left edge and between the next two feet are
        // not extra toes. Keep the small light beside the long toe.
        lift({18,29,30});
        clearInk(115,262,120,277);
        clearInk(141,255,157,275);
        clearInk(241,254,247,276);
        taper({154.4,263.1,.82},{153.4,265.9,.86},{152.7,268.4,.44});

        // The returning pair can only be followed between the two
        // crossings. The short lower arc is dim against the lawn.
        clearInk(306,282,372,300);
        lift({4,8,10});
        taper({329.1,283.8,1.06},{319.2,288.9,1.12},{312.1,293.4,.63});
        taper({334.6,284.8,.96},{326.2,291.2,1.11},{318.7,295.2,.68});
        taper({370.8,286.7,.66},{358.1,291.1,.7},{344.7,292.3,.74});
        clearInk(358,298,419,323);
        lift({0,1});
        taper({362,308,.98},{376.9,312.4,1.03},{391.7,317.6,.72});
        taper({368.1,316.6,.44},{374.9,318.3,.61},{382.9,316.7,.48});
        joint({{394.8,315.8},{398,313.2},{401.8,311.9},{403.5,313.7},
               {401.6,317.2},{399.3,319.2},{395.8,319.6}});
        joint({{404.3,316.7},{405.7,316.1},{406.5,319.6},{404.4,319.9}});
        joint({{409.1,317.9},{411.5,317.2},{413.2,319.7},{409.2,320.1}});
    }
    void reachBack(){
        // 7569. The folded leading foot is visible again under
        // the elbow. Its two tips reappear at different heights.
        clearInk(105,196,137,233);
        lift({56,62,63,75});
        taper({111.2,199.5,.57},{113.8,206.6,.75},{116.3,211.8,.46});
        taper({118.3,209.2,.96},{121.8,218.3,.86},{126.9,225.2,.48});
        taper({123.2,208.7,.82},{127.1,218.6,1.07},{130.2,227.2,.54});
        lift({35});
        clearInk(170,241,177,264);

        // Two upper strokes of the rear fan stop short of the heel.
        // The lower one tucks behind it. Preserve the long shin.
        lift({12,14,15});
        clearInk(292,279,325,305);
        taper({296.8,282.6,.87},{308.9,292.6,1.06},{319.05,300.65,.54});
        taper({297.3,288.2,.98},{306.6,295.2,1.14},{317.4,302.7,.67});
        taper({309.6,289.4,.63},{316.8,294.1,.99},{323.5,298.6,.64});

        // The edge at x370 belongs to the raised foot. There is
        // a band of grass before the two points of the last support.
        clearInk(353,310,416,337);
        lift({0,2,3,5,6,7,8,9,13});
        taper({362.8,312.8,.66},{367.9,315.4,.89},{370.4,316.7,.58});
        taper({371.8,316.7,.88},{376.5,318.1,1.47},{382.4,320.3,.74});
        taper({403.1,326.9,.73},{389.7,327.5,.93},{376.1,330.1,.51});
        taper({402.7,331.6,.81},{391.4,332.1,.85},{381,333,.47});
        joint({{405.3,326.3},{408.4,325.9},{413.2,328.1},{414.3,330},
               {410.1,332.5},{407.2,332.4}});
    }
    void swingHigh(){
        // 7570. Two bent feet. Retain the slit inside the raised
        // toe rather than drawing through the far side of the foot.
        clearInk(102,166,115,192);
        clearInk(144,194,157,212);
        lift({57,65,75,97});
        clearInk(230,244,261,285);
        lift({23,28,30});
        mend(35,25,29,{{251.8,267.6},{248.6,262},{246.6,260.2},
                       {248.7,265.1},{251.2,269.3},{253,274}});
        mend(35,58,60,{{246.8,260.1},{246.4,258.6}});
        clearInk(291,254,319,282);
        lift({22,25});
        mend(32,18,24,{{312.8,273.2},{310.6,270.4},{306,266.5},
                       {303.9,264.4},{303.3,265.3},{308.8,271.1}});

        // At full extension preserve the ink inside each support.
        // Tiny isolated flecks above the heels are behind the feet.
        lift({0,1,4,7,8,10,13,14,15,16,17});
        clearInk(330,306,448,338);
        mend(18,8,25,{{318.4,316.6},{326.4,319.2},{328.2,318.5},
                      {322.2,316.1},{312.2,312.8},{310.1,311.1},
                      {312.5,311.3},{320,314.1},{327.4,316.8},{329.5,318.8}});
        taper({415.9,326.5,.81},{401.8,328.3,.99},{389.7,331.6,.89});
        taper({416.9,331.8,1.07},{405.7,332.4,.92},{394.7,332.8,.59});
    }
    void foldFront(){
        // 7571. The rake of the stone behind the first toe continues
        // to the ground. The actual toe turns up at y173. Likewise the
        // faint horizontal return beyond the ankle belongs to the set.
        clearInk(99,138,155,191);
        clearInk(168,189,180,209);
        lift({51,54,56,65,75,90,94,102});
        mend(105,7,11,{{131.7,154.8},{127.2,165.3},{121.2,172.5},
                       {120.4,174},{123.5,173.2},{128.3,166.5},{132,158}});
        taper({126.4,147.7,.85},{123.2,156.8,1.02},{120.5,167.9,.61});
        taper({128.4,157.3,.76},{125.3,163.8,.86},{122,168.9,.53});

        // The middle foot is in front of the stone. Follow the two
        // pale diagonals as far as their common end, leaving the next
        // upright pair untouched under the far foot.
        clearInk(179,166,225,197);
        lift({64,68,71,72,77,78,79,82,84});
        taper({192.1,162.6,.82},{205,167.4,1.16},{216.3,173.6,1.02});
        taper({188.2,164.8,.96},{201.8,171.9,1.25},{216.4,177.1,1.23});
        taper({186.4,166.8,.63},{191.4,170.9,.91},{196,173.8,.44});

        // The raised pair sweeps behind the hock. Keep the overlap
        // with the lower ankle and the free end of the dangling foot.
        clearInk(239,269,321,309);
        lift({5,12,16,17,19,20,22,23});
        taper({283.4,272.6,1.24},{266.5,277.2,1.21},{247.9,278.7,.95});
        taper({293.1,272.1,1.19},{273.3,281,1.21},{248.6,281.6,1.21});
        mend(15,17,27,{{313.6,298.8},{303.5,294.4},{298.3,291.2},
                       {295.7,289.1},{298.6,289.4},{303.8,291.5},{310,293.6}});
        clearInk(374,311,444,337);
        lift({1,3,4,31});
        taper({429.4,329.4,.97},{417.9,330.4,.86},{403.6,330.3,.62});
        taper({430,332.7,.95},{422.7,333.5,.82},{414.3,333.2,.54});
    }
    void bendToSpring(){
        // 7572. As the set moves right a rail crosses the far toes
        // and the face of the marker appears again below them.
        clearInk(129,118,159,160);
        clearInk(206,150,249,176);
        lift({65,66,67,69,73,75,84,86,96,99,111});
        mend(106,18,44,{{157.6,135.9},{158.7,136.5}});
        taper({143.5,125.7,.72},{145.8,135.6,.94},{147.4,144.6,.43});
        lift({80,81,82,85,87});
        taper({222.8,143.1,.56},{233.4,147.3,.77},{248.1,154.3,.66});
        taper({224.2,146.6,.74},{236.5,152.4,.84},{246.9,157.1,.59});
        taper({225.2,149.4,.89},{227.7,154.8,.77},{229.4,159.5,.83});
        taper({233.1,152.6,.78},{232,156.6,.78},{231.1,159.6,.64});

        // The last planted toes lean into the turf. Their two
        // nearly level edges run only as far as the ankle divider.
        lift({0,2,3,7,10,11,12,16,25});
        clearInk(392,312,463,337);
        taper({428.8,323.8,1.09},{414.4,324.2,.75},{400.2,326.7,.5});
        taper({429,328.7,1.28},{413.6,329.3,.94},{398.9,328.8,.62});
        taper({451.5,329.4,.61},{440.2,329.8,.82},{430.6,330.6,.58});
        taper({451.1,333.2,.92},{441.8,333.9,1.02},{432.1,333.3,.55});
        joint({{452.1,331.3},{456.8,329.8},{460.1,329.6},{463.1,330},
               {461.1,332.8},{454.4,334.2},{452.5,333.3}});
    }
    void spring(){
        // 7573 and its hold. The rail moves on through the open
        // interval between the raised toes. The bent lower foot
        // in front of them has three separately visible ridges.
        clearInk(165,134,181,149);
        clearInk(262,161,313,187);
        lift({38,49,50,69});
        mend(56,16,22,{{285.3,168.3},{292.7,167.2},{294.7,166.1},
                       {291.8,165.6},{286.9,166.2}});
        mend(42,4,8,{{300.5,177.9},{293.8,179.7},{287.1,180.1},
                     {287.6,180.6},{295.7,180.7},{299.2,180.4}});
        // Grass and dark return strokes show through this opening.
        // In particular there is no third pale shaft. Preserve the
        // stationary right border and the toes already outside it.
        clearInk(410,216,460,280);
        clearInk(424,321,453,336);
        lift({0,10,11,13,14,15,16,18,20});
        taper({448.1,324.4,.59},{438.8,325.3,.62},{429.4,327.4,.42});
    }
    void trailAtRight(bool returning){
        // 7575–76. The second knee is higher than the first. Remove
        // the false light between the shins and beside the heel.
        // The same field moves past both openings.
        clearInk(400,154,482,294);
        lift({0,1,2,3,4,5,6,7,8,9,10,11,12,17,20,25});

        // Two heel plates, a low crosspiece, then three nearly
        // vertical crests. The last one curls back into the middle.
        joint({{462.6,241.9},{461.1,243.3},{461.9,249.1},{463.4,252.3},
               {465.4,252.1},{466.3,249.9},{465.5,244.5},{464.2,242.3}});
        joint({{461.8,253.5},{461.3,257.5},{461.9,263.},{464.2,262.4},
               {468.7,263.8},{469.,260.6},{467.8,257.5},{464.8,254.7}});
        joint({{460.,266.},{459.4,268.8},{462.2,270.1},{469.8,270.5},
               {471.,269.6},{470.1,265.2},{467.4,265.9},{462.4,265.}});
        taper({461.9,272.,1.45},{462.2,284.,1.6},{463.,296.2,1.16});
        taper({466.1,272.5,1.1},{466.6,285.2,1.08},{466.,298.7,1.1});
        taper({470.1,271.6,1.1},{470.8,285.1,1.54},{468.4,298.9,.94});

        // The edge cuts the second heel and its shorter outer mark.
        // The part beyond the photographed boundary is unresolved.
        joint({{482.9,235.3},{480.3,238.8},{482.9,242.5},{483.4,248.3},
               {488.,248.},{488.,241.8},{485.9,237.6}});
        joint({{483.2,249.8},{481.8,254.5},{481.5,257.6},{488.,257.},
               {488.,251.6},{486.1,250.4}});
        joint({{481.6,259.6},{480.7,262.6},{481.6,265.8},{488.,266.},
               {488.,260.4},{485.9,260.0}});
        // The second ridge comes into view on the half-step. Use
        // the width of the entering toe on 7577 and let the exposed
        // toe swing free. Stretching the first one to the gate would
        // close the ink channel before the next drawing.
        if(returning){
            taper({483.6,267.8,1.04},{485.3,282.,1.36},{487.7,291.1,.72});
            joint({{486.8,267.8},{488.,276.},{489.4,284.3},{491.2,293.},
                   {493.5,294.1},{494.,289.6},{492.2,281.2},{491.1,271.},
                   {489.4,267.8}});
            return;
        }
        joint({{482.2,267.8},{482.5,273.9},{484.,284.},{485.5,289.8},
               {488.,292.3},{488.,287.6},{486.6,279.4},{484.6,268.8}});
        joint({{486.5,267.9},{487.,273.7},{488.,277.},{488.,267.8}});
    }
    void turnDown(){
        // 7577–78. The exposed stone slides behind the legs. The
        // dimmer of the two near lines stops above a black hook.
        // Keep the hook and the strip of original ink inside the foot.
        clearInk(378,108,476,240);
        lift({0,1,2,3,5,6,7,9,18,23});
        joint({{442.7,184.5},{441.1,186.4},{443.,193.5},{442.5,201.6},
               {444.9,204.1},{448.2,205.6},{448.,202.8},{445.1,200.8},
               {446.,193.8},{444.2,187.}});
        joint({{440.6,206.6},{441.5,211.5},{445.,213.2},{449.3,211.7},
               {449.8,207.6},{448.7,206.6},{446.5,208.6},{443.2,207.9}});
        taper({443.9,214.5,1.04},{447.1,227.,1.01},{449.5,239.4,.45});
        taper({449.,213.5,1.4},{452.2,225.9,.42},{455.3,238.9,.32});

        // The pale link crossing the far instep belongs to the ankle.
        // At its outer end the light turns down into three uneven tips.
        joint({{465.,211.5},{466.2,214.1},{469.5,214.4},{474.7,212.1},
               {477.1,210.6},{475.,205.9},{473.3,206.1},{471.,208.7}});
        taper({466.8,215.7,.81},{469.,225.3,.92},{470.5,235.2,.41});
        taper({472.2,215.4,1.73},{474.5,229.,1.92},{477.5,241.1,1.43});
        taper({476.7,213.2,1.25},{480.7,226.5,2.24},{481.3,240.,1.41});
    }
    void passTheTree(){
        // 7579–80. The tree passes through the opening. It must not
        // form a black web between the ankles, or a third leg above.
        clearInk(360,72,462,198);
        lift({5,7,8,9,13,21,26,28,34,43,68});
        mend(20,17,38,{{460.,167.5},{462.,167.3}});
        taper({429.2,162.9,1.53},{432.3,177.3,1.7},{437.2,190.4,1.08});
        taper({433.8,161.1,1.05},{437.,176.6,1.14},{440.2,190.2,1.22});
        taper({436.1,158.2,1.04},{441.,174.4,1.34},{442.4,188.7,.82});
        taper({453.9,168.5,.87},{455.6,181.1,.87},{459.,193.,.72});
        taper({458.,168.6,1.11},{460.3,182.1,1.24},{463.3,195.5,1.03});
        taper({462.6,169.2,1.43},{466.4,181.8,2.03},{467.8,193.3,1.6});
    }
    void clearTheRail(){
        // 7581–82. The short bright bar at the left of the toes
        // remains on the rail. The two visible lines below the first
        // ankle differ in length. The other foot still shows three.
        clearInk(353,41,458,163);
        lift({19,20,23,24,26,28,32,33,34,42,43,47,48,54});
        taper({415.8,114.8,.54},{423.7,126.7,1.79},{431.,141.9,.83});
        taper({419.9,110.7,.74},{426.7,122.,1.22},{431.8,134.3,.51});
        joint({{436.6,114.1},{436.7,117.3},{438.6,120.3},{441.8,121.},
               {444.7,121.5},{447.3,121.3},{448.3,119.5},{447.,117.2},
               {444.6,116.},{441.9,115.5},{438.6,114.1}});
        taper({439.6,122.6,1.21},{444.8,135.7,1.08},{448.1,143.2,.58});
        taper({443.6,123.,.54},{449.,137.1,1.16},{454.4,152.4,.98});
        taper({448.4,122.4,.95},{453.,135.,1.84},{456.9,144.9,.85});
    }
    void crossInAir(){
        // 7583–84. The near shin crosses the heel. Both groups
        // fan out below it, but the inner group ends much sooner.
        clearInk(305,8,422,96);
        lift({44,46,51,53,72,82});
        joint({{381.3,66.2},{383.5,68.7},{387.2,68.4},{391.4,68.1},
               {395.6,67.9},{393.1,65.7},{387.7,64.3},{383.4,65.}});
        taper({385.7,69.7,1.14},{394.,81.1,1.28},{403.4,95.2,1.15});
        taper({391.6,70.,1.47},{399.8,81.5,2.28},{407.2,94.5,1.69});
        taper({396.8,69.4,1.04},{405.1,81.,1.27},{409.1,91.4,.74});
        taper({411.9,78.9,1.4},{419.9,89.5,1.7},{428.,104.3,1.61});
        taper({416.5,76.2,1.3},{424.8,88.3,1.58},{432.2,103.3,1.51});
        taper({419.3,70.1,1.44},{428.1,84.7,1.52},{436.,99.4,.91});
    }
    void foldBehind(){
        // 7585–86. Only the horizontal shaft is visible across
        // the folded toes. Keep the original contours at both ends.
        clearInk(274,5,388,49);
        lift({119});
        mend(121,21,31,{{308.7,32.9},{315.5,32.1},{319.3,30.2}});
    }
public:
    explicit Gallop(Pose& drawing):pose(drawing),bones(pose.bone){}
    void restore(bool returning){
        switch(pose.key){
            case 7497: firstStride();break;
            case 7498: passingHeel();break;
            case 7499: verticalShin();break;
            case 7500: foldAtCrossing();break;
            case 7501: doubleSupport();break;
            case 7502: crossedHeels();break;
            case 7503: feetAboveGround();break;
            case 7504: lastReach();break;
            case 7566: gather();break;
            case 7567: turnUnder();break;
            case 7568: releaseFront();break;
            case 7569: reachBack();break;
            case 7570: swingHigh();break;
            case 7571: foldFront();break;
            case 7572: bendToSpring();break;
            case 7573: spring();break;
            case 7575: trailAtRight(returning);break;
            case 7577: turnDown();break;
            case 7579: passTheTree();break;
            case 7581: clearTheRail();break;
            case 7583: crossInAir();break;
            case 7585: foldBehind();break;
        }
    }
};

class Passing {
    using Aperture=playphraseme::relief::CroppedPath;
    Pages pages;
    Gesture body;
    Aperture frame;
    Pose combined;
    bool exposed=false,entering=false,striding=false;
    // On the two returns the near shoulder runs into the far wrist
    // on the same stroke. On the last lift the two long toe ends
    // are indexed with that farther figure. Choose the pair as one
    // drawing, including its ink and interior openings.
    static bool leftPair(const Curve& line){
        return line.owner==1 || line.owner==2;
    }
    Point project(Point p)const{
        Point q=body.point(p);
        if(exposed && combined.key==7575 && p.y>=267.)return q;
        return exposed?frame.expose(p,q+shift())-shift():q;
    }
    void receive(const Book& score,Cue cue){
        Pages reverse{score,cue.drawing};
        Gesture arrival(reverse,cue);
        if(cue.phase()!=.5 || length2(arrival.shift()-body.shift())>1.e-8 ||
           length2(arrival.lights().at(0)-body.lights().at(0))>1.e-8 ||
           length2(arrival.lights().at(1)-body.lights().at(1))>1.e-8)
            throw std::runtime_error("Unregistered turn at the left edge");
        // Keep a single surface per performer. A stretched half-socket
        // or a partial replacement of the jaw changes the expression.
        combined=body.key();
        auto join=[&](Lines& visible,const Lines& next){
            visible.erase(std::remove_if(visible.begin(),visible.end(),leftPair),visible.end());
            for(auto& line:visible)for(auto& p:line.knots)p=project(p);
            for(const auto& line:next)if(leftPair(line)){
                auto& copy=visible.emplace_back(line);
                for(auto& p:copy.knots)p=arrival.point(p);
            }
        };
        join(combined.ink,arrival.key().ink);
        join(combined.bone,arrival.key().bone);
    }
public:
    Passing(const Book& book,Cue cue):pages{book},body(pages,cue){
        int n=cue.drawing;
        // Use the same side of the half-step as the original gesture.
        // The final stride selects the first crouch one sample early.
        const int pose=body.key().key;
        bool cycle=pose>=7497 && pose<=7504;
        bool push=pose>=7566 && pose<=7573;
        bool flight=n>=7575 && n<7587 && pose>=7575 && pose<7587;
        if((n>=7497 && n<7575 && (cycle||push)) || flight){
            striding=true;
            combined=body.key();
            Gallop(combined).restore(n==7576 && cue.step!=0);
            if(!flight)return;
        }
        if(!cue.step || book.pose(n).key==book.pose(n+1).key)return;
        bool crossing=n>=7341 && n<7392;
        // The far heel is closed by the right gate on the last
        // half-step before the toes swing entirely into view.
        if(flight && pose==7575){
            exposed=true;
            for(const auto& curve:combined.bone)
                frame.observe(curve.knots,Aperture::Right,.18,1.8,5.);
            return;
        }
        bool leap=n>=7581 && n<7587;
        if(!crossing && !leap)return;
        exposed=true;
        entering=cue.phase()==.5 && (n==7375 || n==7383 || n==7390);
        for(const auto& curve:body.key().bone){
            auto& path=curve.knots;
            if(leap)frame.observe(path,Aperture::Top,.18,2.,10.);
            if(!crossing || (entering && leftPair(curve)))continue;
            if(curve.owner==1)frame.observe(path,Aperture::Left,.18,2.,12.);
            if(curve.owner==4){
                frame.observe(path,Aperture::Right,.18,2.,12.);
                // The right profile is closed on the last complete
                // sample of the scan, inside the antialiased rim.
                if(body.key().key==7371 || body.key().key==7373)
                    frame.observe(path,Aperture::Right,1.35,4.5,8.);
            }
            if(curve.owner==1 || curve.owner==4)
                frame.observe(path,Aperture::Bottom,.18,2.,10.);
        }
        if(entering)receive(book,cue);
    }
    const Pose& key()const{return (entering||striding)?combined:body.key();}
    Point shift()const{return body.shift();}
    const std::vector<Point>& lights()const{return body.lights();}
    Point point(Point p)const{return entering?p:project(p);}
};
} // namespace runhome
#define Gesture Passing
#define Handoff HeldChest
#include "../../films/skeleton-dance/windows/w29/program.hpp"
#undef Handoff
#undef Gesture
