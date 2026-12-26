#pragma once
#include "scene.hpp"

namespace playphraseme::relief {
// The field behind the diving stack shows through the arms, but
// the recess between the ribs is dark. Follow the inside edges of
// the cage on each turn. The nearer ribs, crossed arms, loose hands
// and the grave lip are all exposed in front of this surface.
template<class Place>
inline void ribShadow(Brush& pen,int pose,Place place,Color ink){
    // One drawing is held across the handoff. The performer supplies
    // the same placement as for the ivory drawing at this instant.
    auto start=[&](Point p){pen.m(place(p));};
    auto turn=[&](Point a,Point b,Point c){pen.b(place(a),place(b),place(c));};
    switch(pose){
        case 7588:
            start({99.,114.});
            turn({114.,117.},{118.,132.},{112.,158.});
            turn({108.,186.},{101.,211.},{85.,217.});
            turn({69.,222.},{71.,201.},{76.,180.});
            turn({82.,154.},{91.,123.},{99.,114.});
            break;
        case 7589:
            start({101.,149.});
            turn({119.,150.},{120.,174.},{116.,195.});
            turn({114.,225.},{108.,250.},{95.,253.});
            turn({78.,257.},{80.,233.},{84.,210.});
            turn({90.,181.},{91.,158.},{101.,149.});
            break;
        case 7591:
            start({103.,188.});
            turn({119.,188.},{126.,203.},{124.,227.});
            turn({123.,259.},{118.,287.},{101.,292.});
            turn({85.,293.},{90.,264.},{93.,242.});
            turn({96.,217.},{98.,198.},{103.,188.});
            break;
        case 7593:
            start({114.,223.});
            turn({131.,224.},{137.,244.},{135.,272.});
            turn({134.,300.},{128.,324.},{115.,328.});
            turn({99.,332.},{102.,305.},{105.,278.});
            turn({108.,249.},{109.,234.},{114.,223.});
            break;
        case 7595:
            start({126.,258.});
            turn({140.,260.},{150.,280.},{149.,304.});
            turn({149.,320.},{145.,327.},{128.,329.});
            turn({119.,330.},{117.,319.},{119.,303.});
            turn({121.,282.},{119.,267.},{126.,258.});
            break;
        case 7597:
            start({133.,294.});
            turn({148.,294.},{161.,317.},{155.,341.});
            turn({151.,356.},{130.,353.},{129.,332.});
            turn({128.,319.},{128.,304.},{133.,294.});
            break;
        case 7599:
            start({134.,310.});
            turn({144.,311.},{154.,323.},{154.,345.});
            turn({141.,350.},{128.,341.},{134.,310.});
            break;
        default:return;
    }
    pen.close();
    pen.fill(ink);
    // Short returns on the far side divide the dark recess. These
    // fainter strokes travel behind the bright crossing diagonals.
    // The top and bottom edges of each return follow separate arcs.
    auto farEdge=[&](Point a,Point b,Point c,Point d,double radius){
        pen.band(place(a),place(b),place(c),place(d),radius*.6,radius,radius*1.18,radius*.65);
        pen.fill(ink==0x161616?0xbebebe:0xd3c4a9);
    };
    switch(pose){
        case 7588:
            farEdge({89.,149.9},{95.,151.8},{103.,152.8},{111.4,153.3},1.05);
            break;
        case 7589:
            farEdge({93.,185.1},{95.,185.5},{98.,186.3},{103.5,186.5},.97);
            break;
        case 7591:
            farEdge({106.,216.7},{110.,216.3},{116.,216.2},{119.,216.2},.83);
            farEdge({98.,224.7},{103.,228.1},{110.,228.5},{117.,226.8},1.15);
            break;
        case 7595:
            farEdge({132.,292.5},{136.,292.2},{141.,291.8},{145.,290.4},1.);
            farEdge({124.8,304.7},{129.,304.1},{135.,303.9},{139.8,303.1},1.08);
            break;
        default:break;
    }
}
} // namespace playphraseme::relief
