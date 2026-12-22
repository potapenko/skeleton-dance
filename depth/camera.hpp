#pragma once
#include "../engine/clock.hpp"
#include "planes.hpp"

namespace playphraseme::relief {
#ifdef PLAYPHRASEME_EMPTY
inline constexpr bool emptySet=true;
#else
inline constexpr bool emptySet=false;
#endif
// Each entry is a photographed section, not a production window. Words
// describe planes that an artist can independently inspect at that cue.
enum class View { Paper, Flash, Eyes, Pull, Perch, Tower, Dog, Cats, Visitor,
    Mouth, Solo, Answer, Hide, Reply, Throw, Burst, Roll, Heads, Entry,
    Pairs, Balance, Strikes, Laugh, Bow, Fold, Collapse, Crow, Gather,
    Race, Lid, Card };
struct Shot {
    int first;
    View view;
    const char *subject,*contact,*distance;
};
inline constexpr std::array<Shot,31> shots{{
    {0,View::Paper,"credits","staff","black paper"},
    {417,View::Flash,"bolts","instantaneous flash","storm"},
    {449,View::Eyes,"glints","eyelid opening","darkness"},
    {512,View::Pull,"owl","talons and changing bough","revealed disc"},
    {561,View::Perch,"owl and bats","perch","moon behind the talons"},
    {1158,View::Tower,"bats and spider","bell stem and tower","moon through bays"},
    {1438,View::Dog,"hound","paws on the bank","disc behind the throat"},
    {1590,View::Cats,"two cats","side stones","hedge and crosses"},
    {2208,View::Visitor,"visitor and coats","hands over the cap","willow over the moon"},
    {2518,View::Mouth,"teeth and ribs","mouth aperture","empty cemetery"},
    {2554,View::Solo,"soloist","sliding roll under a planted toe","crooked grove"},
    {3013,View::Answer,"calling owl","right bough","moon"},
    {3069,View::Hide,"hiding dancer","marker and fingers","broken rail"},
    {3197,View::Reply,"second call","right bough","returning moon"},
    {3261,View::Throw,"detached skull","cap and gripping fingers","low rail"},
    {3333,View::Burst,"feathers","bough and feet","disc behind the burst"},
    {3397,View::Roll,"rolling skull","five impacts","outer hedge"},
    {3525,View::Heads,"four faces","bevel and necks","sloping fence"},
    {3653,View::Entry,"quartet","footfalls","trees behind obelisk"},
    {4334,View::Pairs,"paired dance","crossing wrists","held grove"},
    {4874,View::Balance,"inverted pair","head and ankles","reverse pan"},
    {5389,View::Strikes,"musicians","rib and striking tip","growth behind trunks"},
    {5893,View::Laugh,"approaching skull","hinge of jaw","recessed stone"},
    {6277,View::Bow,"cat and player","bow against tail","broken rail"},
    {6517,View::Fold,"crossed limbs","feet on lawn","rising field"},
    {6697,View::Collapse,"final blow","falling ribs","same trees and flowers"},
    {7117,View::Crow,"rooster","toes on rail","dawn hedge"},
    {7237,View::Gather,"four bodies","shared ground","morning grove"},
    {7497,View::Race,"stack of heads","running feet and grave","travelling fence"},
    {7588,View::Lid,"stray bone","lip of grave","still roll under iris"},
    {7807,View::Card,"end lettering","card","black paper"}
}};
inline const Shot& shot(int drawing){
    if(drawing<0||drawing>=7936)throw std::out_of_range("Outside the film");
    return *std::prev(std::upper_bound(shots.begin(),shots.end(),drawing,
        [](int n,const Shot& s){return n<s.first;}));
}
// Two cubic ramps with a quiet interval. Use pose (including its hold)
// rather than the wall clock. A cut or a new process never starts a loop.
inline double sweep(double pose,double a,double b,double c,double d,double extent){
    return extent*window(pose,a,b,c,d);
}
inline Camera parallax(const Cue& cue,Point left={}){
    const double t=cue.pose();
    switch(shot(cue.drawing).view){
        case View::Perch:
            // The owl, reaching fingers, swaying perch and toe stay registered.
            return {sweep(t,656,714,761,824,1.8)+sweep(t,906,934,990,1019,-1.3),.16};
        case View::Tower:{
            // Match the three-and-a-half-second study, before the first bat.
            double u=(cue.globalFrame-2898)/209.;
            return {4.5*bell(u,.5,.27)*window(u,0,.29,.71,1.),1.};
        }
        case View::Dog:
            // The high tips turn during the rounded breath. The moon
            // waits with the muzzle until the body starts rising.
            return {sweep(t,1472,1491,1532,1568,1.85),.23};
        case View::Cats:
            // A single lateral accent bookends the second tug. Let the
            // eight five-drawing rests sit on the same projection.
            return {sweep(t,1680,1747,1793,1842,2.45)
                   +sweep(t,1857,1865,1930,1937,-1.55)
                   +sweep(t,2171,2208,2249,2298,2.85),.22};
        case View::Visitor:
            return {sweep(t,2171,2208,2249,2298,2.85),.22};
        case View::Hide:
            // The field is completely clear from 3125 to 3144.
            return {sweep(t,3082,3098,3106,3117,-2.65),.31};
        case View::Roll:
            return {sweep(t,3401,3434,3450,3473,2.05),.26};
        case View::Solo:
            // The camera passes the paper seam. Evaluate travel before
            // modulo reduction. The landing and the turn share an origin.
            return {3.9*std::tanh((left.x-236.82)/1200.),.33};
        case View::Entry:case View::Pairs:case View::Balance:
            // Continuous through two long rests and the reversal. On a
            // level hold a change of pose alone cannot move the set.
            return {4.1*std::tanh((left.x+1230.1875)/2250.),.33};
        case View::Laugh:
            return {sweep(t,5905,5929,6049,6073,2.4),.33};
        case View::Fold:
            return {.146*(left.x-1571.75),.33};
        case View::Gather:case View::Race:case View::Lid:
            // Preserve the final offset when the paper stops. The grave
            // can keep moving in front of the fixed hedge and rail.
            return {3.7*std::tanh((left.x-1562.875)/1420.),.33};
        default:return {};
    }
}
} // namespace playphraseme::relief
