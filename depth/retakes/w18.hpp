#pragma once
#include "tablet.hpp"
#include "../../films/skeleton-dance/windows/w18/actors.hpp"

namespace quartet {
// A line where the camera ended the drawing is not an edge of bone.
// Use a complete neighbouring drawing on the ascent and on the return.
// Keep each measured joint, depth order, tangents and incident light.
class HighStep : public Dancers {
    Book pages;
    // Interpolate a measured loop with cubic arcs. Limit both handles by
    // the shorter incident edge, down to zero at the tips of a sharp notch.
    static Point handle(Point a, Point b, Point c) {
        Point left=b-a,right=c-b;
        double l=std::sqrt(length2(left)), r=std::sqrt(length2(right));
        if (std::min(l,r)<.001) return {0,0};
        double turn=unit(1.+dot2(left,right)/(l*r));
        return (left*(1./l)+right*(1./r))*(turn*std::min(l,r)/6.);
    }

    // Recover only the missing crest. The opposite exposure supplies
    // the arc above the moving chord, in the same geometric phase as
    // the rest of this pose. Leave the jaw, arms, ribs and legs on
    // their own outlines. In particular the knees can cross a beat
    // before either hand moves from the shoulder.
    using Outline=std::vector<Point>;
    static Outline crown(const std::vector<Curve>& other,int slot,
                         const Exposure& page,const Motion& warp,Point a,Point b,bool returning=false){
        const double level=(a.y+b.y)*.5;
        Outline best;
        double span=0.;
        auto intersect=[&](Point p,Point q){
            return mix(p,q,(level-p.y)/(q.y-p.y));
        };
        for(const auto& loop:other)if(loop.actor==slot){
            Outline path;
            for(Point p:loop.knots)path.push_back(warp(page.camera(p)));
            auto start=std::find_if(path.begin(),path.end(),[&](Point p){return p.y>=level;});
            if(start==path.end())continue;
            std::rotate(path.begin(),start,path.end());
            Outline arc;
            Point prev=path.front();
            for(size_t i=1;i<=path.size();++i){
                Point p=path[i%path.size()];
                if(p.y<level){
                    if(prev.y>=level)arc.push_back(intersect(prev,p));
                    arc.push_back(p);
                }else if(prev.y<level){
                    arc.push_back(intersect(prev,p));
                    double extent=std::abs(arc.back().x-arc.front().x);
                    double offset=(arc.back().x+arc.front().x-a.x-b.x)*.5;
                    if(extent>span && std::abs(offset)<12.){span=extent;best=arc;}
                    arc.clear();
                }
                prev=p;
            }
        }
        if(span<6.)throw std::runtime_error("No visible arc on the neighbouring crown");
        if((best.back().x-best.front().x)*(b.x-a.x)<0.)std::reverse(best.begin(),best.end());
        const double left=best.front().x,width=best.back().x-left;
        double crest=level;
        if(returning)for(auto p:best)crest=std::min(crest,p.y);
        for(Point& p:best){
            double u=(p.x-left)/width;
            if(returning){
                // A short chord at the aperture is much narrower than
                // the crown that crosses it. Keep the photographed span
                // at the top. Ease the small horizontal correction into
                // the two visible temples, where the contours meet.
                double join=ease(unit((p.y-crest)/(level-crest)));
                double centre=(a.x+b.x)*.5;
                p.x=centre+(u-.5)*lerp(width,b.x-a.x,join);
            }else p=mix(a,b,u)+Point{0.,p.y-level};
        }
        return best;
    }
    // The four crowns on the way down are fully back in view before
    // their eyes change pose. Cut across the unbroken side walls of
    // the vault, above the sockets, instead of joining on the top row.
    static Outline returningArc(const Outline& path,const Motion& move,
                                const std::vector<Curve>& other,int slot,
                                const Exposure& neighbour,const Motion& warp){
        const auto count=path.size();
        for(size_t i=0;i<count;++i){
            auto p=path[i],q=path[(i+1)%count];
            if(p.y>.6||q.y>.6||std::abs(p.x-q.x)<9.)continue;
            double level=(move(p).y+move(q).y)*.5+4.7;
            auto vertex=[&](size_t j){return move(path[j%count]);};
            size_t a=i+count,b=a+1;
            while(a>i && vertex(a).y<level)--a;
            while(b<a+count && vertex(b).y<level)++b;
            if(b>=a+count)throw std::runtime_error("No exposed temples on the return");
            auto meet=[&](Point x,Point y){
                return mix(x,y,(level-x.y)/(y.y-x.y));
            };
            Point l=meet(vertex(a),vertex(a+1)),r=meet(vertex(b),vertex(b-1));
            auto profile=crown(other,slot,neighbour,warp,l,r,true);
            for(size_t j=b;j<=a+count;++j)profile.push_back(vertex(j));
            return profile;
        }
        return {};
    }
    static void trace(Brush& pen,const std::vector<Curve>& group,int slot,
                      const Exposure& page,const Motion& move,const std::vector<Curve>& other,
                      const Exposure& neighbour,const Motion& warp,bool returning){
        for(const auto& loop:group)if(loop.actor==slot){
            Outline origin,points;
            for(Point p:loop.knots)origin.push_back(page.camera(p));
            auto first=std::find_if(origin.begin(),origin.end(),[](Point p){return p.y>.6;});
            if(first!=origin.end())std::rotate(origin.begin(),first,origin.end());
            if(returning)points=returningArc(origin,move,other,slot,neighbour,warp);
            for(size_t j=points.empty()?0:origin.size();j<origin.size();){
                if(origin[j].y>.6){points.push_back(move(origin[j++]));continue;}
                size_t k=j+1;
                while(k<origin.size()&&origin[k].y<=.6)++k;
                Point a=move(origin[j]),b=move(origin[k-1]);
                if(std::abs(a.x-b.x)>9.){
                    auto top=crown(other,slot,neighbour,warp,a,b);
                    points.insert(points.end(),top.begin(),top.end());
                }else{
                    // The cut ends of the two narrow arms have no
                    // exposed joint beyond the edge in this position.
                    for(size_t i=j;i<k;++i)points.push_back({move(origin[i]).x,-.25});
                }
                j=k;
            }
            const auto count=points.size();
            pen.m(points[0]);
            auto tangent=handle(points.back(),points[0],points[1]);
            for(size_t i=0;i<count;++i){
                Point p=points[i],q=points[(i+1)%count];
                auto next=handle(p,q,points[(i+2)%count]);
                pen.b(p+tangent,q-next,q);
                tangent=next;
            }
            pen.close();
        }
    }
    // Illuminate the vector coverage once. An exposed lower edge catches
    // cooler light than the centre of the same piece of bone. Keep one
    // incident field across the cheek, teeth and lower jaw.
    static void illuminate(Brush& pen, Point skull) {
        auto c=pen.c;
        double l,t,r,b;
        cairo_path_extents(c,&l,&t,&r,&b);
        cairo_path_t *shape=cairo_copy_path(c);
        cairo_new_path(c);
        Layer bound(c);
        cairo_rectangle(c,l-2,t-2,r-l+4,b-t+4);
        cairo_clip(c);
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        cairo_append_path(c,shape);
        cairo_path_destroy(shape);
        pen.fill(0xffffff);
        auto coverage=cairo_pop_group(c);
        Gradient moon(skull.x-5,skull.y-10,213);
        moon.at(0,0xfffae3);
        moon.at(.13,0xfff0ce);
        moon.at(.21,0xf2dbb5);
        moon.at(.43,0xf9e6c2);
        moon.at(.74,0xe7d2ac);
        moon.at(1,0xddc99f);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(moon.p,CAIRO_DITHER_BEST);
#endif
        cairo_set_source(c,moon.p);
        cairo_mask(c,coverage);
        pen.innerLight(coverage,{-0.55,-1.35},0x695777,.86);
        cairo_pattern_destroy(coverage);
    }
    // The ring is drawn on a sixteen-sheet cycle. A sheet describes four
    // places in the frame. The next visit to a place can be a
    // different performer, and the last visits run in reverse.
    static int sheet(const Book& book, int n) {
        if (!((n>=4366 && n<=4426) || (n>=4494 && n<=4558))) return 0;
        for (int i=4366;i<=4381;++i)
            if (book[i].pose==book[n].pose) return i;
        return 0;
    }

    struct Step {
        const Exposure& page;
        int pose, neighbour, slot;
        Motion move;
        Point lower{};
        Step(const Book& book,int key,int other,int role,double t)
            : page(book[key]),pose(sheet(book,key)),neighbour(sheet(book,other)),
              slot(role),move(book,key,other,identity(role,page),t) {
            if (!t) return;
            // The short return of the far arm ends against the near
            // ribs. Its exposed end follows that moving boundary.
            if (slot==1 && pose==4369) {
                Motion near(book,key,other,identity(0,page),t);
                lower=near(page.camera({136.6,137.6}));
            }
            if (slot==2 && rightTurn())
                lower=mix(page.camera(wrist(pose)),book[other].camera(wrist(neighbour)),t);
            int mate=(identity(slot,page)+book[other].quarter)%4;
            feet(move.from,pose,slot,page);
            feet(move.to,neighbour,mate,book[other]);
            // The pair of legs is recorded in the opposite order when
            // the hanging foot clears the upright at the left. The same
            // reversal occurs on two of the four quarter-turn handoffs.
            bool reverse=(slot==0 && mate==0 && std::min(pose,neighbour)==4375 &&
                          std::max(pose,neighbour)==4376) ||
                         (pose==4381 && neighbour==4366 && (slot==0 || slot==2)) ||
                         (pose==4366 && neighbour==4381 && (mate==0 || mate==2)) ||
                         (key==4426 && other==4427 && (slot==0 || slot==2));
            if (reverse) exchange(move.to,7,3);
        }

        static void feet(Skeleton& s,int n,int place,const Exposure& e) {
            auto mark=[&](int i,Point p){s[i]=e.camera(p);};
            if (place==0) {
                // The knee is above the foreshortened, lifted foot.
                // Follow its cap instead of the lower cluster of tips.
                if (n==4366) mark(7,{107,227});
                if (n==4367) mark(7,{104,217});
                if (n==4368) mark(7,{99,205});
                if (n==4369) mark(7,{94,197});
                // When viewed end-on, the two ankles nearly coincide.
                // Follow the three hanging tips independently of the
                // longer foot that points to the right.
                if (n==4373) {
                    mark(8,{101,264}); mark(9,{106,288});
                } else if (n==4374 || n==4375) {
                    std::swap(s[8],s[9]);
                } else if (n==4376) {
                    mark(8,{112,284}); mark(11,{105,260}); mark(12,{108,282});
                }
            }
            if (place==2 && n==4370) mark(11,{375,252});
            if (place==2 && n==4371) mark(11,{379,269});
            if (place==3 && n==4377) {
                // The downward toe and the right-facing toe pass each
                // other. Keep each free tip with its incoming knee.
                mark(8,{194,288}); mark(11,{206,288});
                std::swap(s[9],s[12]);
            }
        }

        // In a tight crossing the weighted warp can pull one foot
        // towards the other ankle. Use the projected line of this
        // particular bone there. Rotate a fan without squeezing its tips.
        Point leg(Point q,int j,bool rigid=false) const {
            Point a=move.from[j], u=move.from[j+1]-a;
            Point b=mix(a,move.to[j],move.amount);
            Point v=mix(move.from[j+1],move.to[j+1],move.amount)-b;
            if (length2(u)<1. || length2(v)<1.) return move(q);
            if (rigid) v=v*std::sqrt(length2(u)/length2(v));
            return b+v*(dot2(q-a,u)/length2(u))+normal(v)*dot2(q-a,normal(u));
        }
        Point at(Point p) const {
            Point q=page.camera(p);
            if (!move.amount) return q;
            if (slot==0) {
                if (pose==4366 && !neighbour && p.x<131. && p.y>220.) {
                    // Carry the knee cap and the shaft together. Ease
                    // the change along the thigh where it meets the hip.
                    double w=std::max(ease(unit((131.-p.x)/22.)),ease(unit((p.y-246.)/9.)));
                    return mix(move(q),leg(q,7),w*ease(unit((p.y-220.)/3.)));
                }
                if (pose==4378 && (!neighbour || neighbour==4379) && p.y>220. &&
                    (p.y>247. || p.x<120.3)) {
                    Point shin=leg(q,10);
                    if (p.y<244.) return mix(move(q),shin,ease(unit((p.y-220.)/24.)));
                    return mix(shin,leg(q,11,true),ease(unit((p.y-251.)/13.)));
                }
                if (pose==4380 && p.x<146. && p.y>238.) {
                    return mix(leg(q,10),leg(q,11,true),ease(unit((p.y-273.)/10.)));
                }
            }
            if (slot==3 && pose==4377) {
                if (p.y>=284. && p.x<201.) return leg(q,8,true);
                if (p.y>264. && p.y<282. && p.x<208.)
                    return mix(move(q),leg(q,7),.62*ease(unit((p.x-162.)/29.)));
                if (p.y>277. && p.x>=201.)
                    return mix(move(q),leg(q,11,true),ease(unit((p.y-277.)/11.)));
            }
            if (slot==2 && p.x>354. && ((pose==4370 && neighbour==4371) ||
                                        (pose==4371 && neighbour==4370))) {
                // The measured toe switches ends as the sole turns.
                // Its parallel strokes travel with the same ankle.
                double start=pose==4370?233.:251.;
                if (p.y>start) return mix(move(q),q+(move.to[11]-move.from[11])*move.amount,
                                            ease(unit((p.y-start)/11.)));
            }
            if (slot==3 && pose==4381 && neighbour==4366 &&
                p.x<155. && p.y>266. && p.y<296.) {
                // The sole swings through the horizontal as the quarter
                // changes. Keep its heel and rays together in this turn.
                if (p.y>274. || p.x>147.5) return leg(q,8,true);
                return mix(move(q),leg(q,8,true),ease(unit((p.y-265.)/10.)));
            }
            if (slot==3 && pose==4378 && p.y>266.) {
                if (p.x<170.5 || (p.x<186. && p.y<284.))
                    return mix(move(q),leg(q,8,true),ease(unit((p.y-266.)/9.)));
                if (p.y>280.) return mix(move(q),leg(q,11,true),ease(unit((p.y-280.)/7.)));
            }
            return move(q);
        }

        // Positive and negative halves of one measured loop. The end
        // of the rear foot and the head of the near thigh meet along a
        // narrow bridge. Only the thigh may move with the front knee.
        static Outline separate(const Outline& src,bool thigh) {
            Outline q;
            auto side=[&](Point p){return thigh ? p.y>=225.55 : p.y<225.55;};
            Point a=src.back();
            for (Point b:src) {
                if (side(a)!=side(b)) q.push_back(mix(a,b,(225.55-a.y)/(b.y-a.y)));
                if (side(b)) q.push_back(b);
                a=b;
            }
            return q;
        }
        // At the right crossing both pale ends of the far shaft
        // belong to the same arm. Follow the photographed wrist
        // as the dancers trade places. The nearby ribs turn separately.
        static Point wrist(int n) {
            return n==4370 ? Point{319.5,139.35} : Point{308.8,149.85};
        }
        bool rightTurn() const {
            return (pose==4370 && neighbour==4371) || (pose==4371 && neighbour==4370);
        }
        Point forearm(Point p) const {
            if (slot==2 && rightTurn() && move.amount) {
                Point a=wrist(pose),b=pose==4370 ? Point{355.,119.3} : Point{358.7,122.95};
                Point u=b-a,v=at(b)-lower;
                return lower+v*(dot2(p-a,u)/length2(u))+normal(v)*dot2(p-a,normal(u));
            }
            // Preserve the width of the short left forearm when it
            // turns nearly vertical between the elbow and shared hand.
            if (p.y<=143. || !move.amount) return at(p);
            Point a{98.7,146.5},b{105.7,160.7};
            Point u=b-a,v=at(b)-at(a);
            if (length2(v)<1.) return at(p);
            Point along=at(a)+v*(dot2(p-a,u)/length2(u))+normal(v)*dot2(p-a,normal(u));
            return mix(at(p),along,ease(unit((p.y-143.)/5.)));
        }
        void contour(Brush& pen,const Outline& src,bool swing=false) const {
            if (src.size()<3) return;
            Outline v;
            v.reserve(src.size());
            for (Point p:src) v.push_back(swing ? forearm(p) : at(p));
            pen.m(v.front());
            auto tangent=handle(v.back(),v[0],v[1]);
            for (size_t i=0;i<v.size();++i) {
                Point p=v[i],q=v[(i+1)%v.size()];
                auto next=handle(p,q,v[(i+2)%v.size()]);
                pen.b(p+tangent,q-next,q);
                tangent=next;
            }
            pen.close();
        }
        // At the crossed ankles the top of the outgoing foot is
        // interrupted by a dark joint. The recorded narrow loop runs
        // across that recess. Preserve the ankle and the underside as
        // separate outlines. The short top return is painted below.
        void crossing(Brush& pen,const Outline& src) const {
            Outline ankle,toe;
            for (Point p:src) {
                if (p.y<290.9 || (p.x<211.4 && p.y<295.1)) ankle.push_back(p);
                if (p.y>295.1 && p.x<225.5) toe.push_back(p);
            }
            contour(pen,ankle);
            // The lower edge reaches the bend below the short cleft.
            toe.insert(toe.end(),{{225.7,304.9},{226.7,304.8},
                                  {227.,304.2},{225.8,302.55}});
            contour(pen,toe);
        }
        // Join the two half contours along their measured outer sides.
        // The internal cut must never contribute a dark edge to the thigh.
        void femur(Brush& pen,const Outline& fromHip,const Outline& toKnee) const {
            Outline joined;
            bool spliced=false;
            for (Point p:fromHip) {
                if (p.x<244.) joined.push_back(p);
                else if (!spliced) {
                    for (Point q:toKnee) if (q.y>=244. || q.x>=250.) joined.push_back(q);
                    spliced=true;
                }
            }
            if (!spliced) throw std::runtime_error("Missing the near femur");
            contour(pen,joined);
        }
        static bool inside(const Outline& path,double l,double t,double r,double b) {
            return std::all_of(path.begin(),path.end(),[&](Point p){
                return p.x>=l && p.x<=r && p.y>=t && p.y<=b;
            });
        }
        bool heel(const Curve& loop) const {
            return pose==4378 && loop.actor==3 && move.amount &&
                   inside(loop.knots,172.,284.3,179.,292.);
        }
        // Depth can change within an actor. The near leg conceals
        // sections of its own far foot before the next sheet opens it.
        bool behind(Brush& pen,const std::vector<Curve>& curves) const {
            if (!move.amount) return false;
            if (slot==3 && pose==4378) {
                for (const auto& loop:curves) if (heel(loop)) contour(pen,loop.knots);
                return true;
            }
            if (slot==2 && pose==4375 && neighbour==4374) {
                pen.band(at({346.6,258.3}),at({353,258.6}),at({359.5,258.2}),at({366,256.5}),
                         1.13,1.67,1.33,1.76);
                pen.band(at({362.4,240.1}),at({362.1,245.9}),at({362.6,251.9}),at({363.6,256.7}),
                         .9,1.12,1.5,1.24);
                return true;
            }
            return false;
        }
        void draw(Brush& pen,const std::vector<Curve>& curves,bool light) const {
            const Outline *hip=nullptr,*knee=nullptr;
            const bool right=light && move.amount &&
                (rightTurn() || (pose==4371 && neighbour==4372));
            const Outline *proximal=nullptr,*distal=nullptr;
            for (const auto& loop:curves) {
                int actor=loop.actor;
                if (!light && pose==4366 && actor==0 &&
                    inside(loop.knots,151.,287.,153.,289.)) actor=1;
                if (light) {
                    // Identify the small pieces by their measured extent,
                    // independently of the ordering in the private book.
                    auto piece=[&](double l,double t,double r,double b) {
                        return inside(loop.knots,l,t,r,b);
                    };
                    if (heel(loop)) continue;
                    if (right) {
                        // On 4370 the lower end was filed with the
                        // passing dancer at the old intersection.
                        bool shoulder=actor==2 && (pose==4370 ? piece(333.,118.,356.,131.)
                                                             : piece(324.,122.,360.,143.));
                        bool hand=pose==4370 ? actor==3 && piece(318.,134.,330.5,142.)
                                             : actor==2 && piece(307.,145.,317.,152.);
                        if (shoulder || hand) {
                            auto& part=shoulder ? proximal : distal;
                            if (part) throw std::runtime_error("Ambiguous far forearm");
                            part=&loop.knots;
                            continue;
                        }
                    }
                    // The return at the old crossing is part of the same
                    // exposed edge. Do not carry it out as a separate fleck.
                    if (move.amount && pose==4370 && actor==0 &&
                        piece(150.6,135.,153.,137.)) continue;
                    if (move.amount && pose==4370 && actor==1 &&
                        piece(130.,134.,152.,152.5)) {
                        if (slot==1) {
                            Outline wrist{{155.1,123.9},{148.9,130.8},{144.5,136.1}};
                            for (Point p:loop.knots) if (p.x<145.) wrist.push_back(p);
                            wrist.insert(wrist.end(),{{148.5,136.8},{155.1,129.5},
                                                       {158.3,125.9},{157.4,123.4}});
                            contour(pen,wrist);
                        }
                        continue;
                    }
                    if (move.amount && pose==4369 && actor==1 &&
                        piece(141.,110.,173.,131.)) {
                        if (slot==1) {
                            // The original shoulder stays on the chest.
                            // Use the two moving ends instead of the old
                            // elbow pick in the shadow behind the jaw.
                            Outline shoulder;
                            for (Point p:loop.knots) if (p.y<117.6) shoulder.push_back(p);
                            contour(pen,shoulder);
                            Point upper=at({161.35,114.75});
                            pen.band(lower,mix(lower,upper,.31),mix(lower,upper,.72),upper,
                                     1.12,1.67,2.28,1.69);
                        }
                        continue;
                    }
                    // The light patches outside the toes continue into
                    // the lawn in the returning negatives. Leave them open.
                    if ((pose==4366 && ((actor==1 && (piece(145.,282.,151.,288.) ||
                        piece(159.,277.,164.,282.))) || (actor==2 && piece(283.,286.,288.,291.)) ||
                        (actor==0 && (piece(166.,291.,169.5,295.) ||
                                      piece(114.,244.,118.,255.))))) ||
                        (pose==4369 && actor==3 && piece(250.,227.,255.,233.)) ||
                        (pose==4370 && actor==1 && piece(230.,213.,234.,218.)) ||
                        (pose==4376 && actor==1 && piece(200.,241.,204.5,245.)) ||
                        (pose==4378 && actor==3 && piece(170.5,292.,175.5,299.)) ||
                        (pose==4378 && actor==0 && piece(124.,282.,130.,288.)) ||
                        (pose==4379 && piece(135.8,285.,140.,295.5)) ||
                        (pose==4381 && actor==3 && piece(123.,284.,134.,291.))) continue;
                    // The first turn of the ankle is carried by two
                    // small loops. Rejoin the wedge below the pelvis.
                    if (pose==4376 && actor==1 && piece(207.,239.,221.,244.)) continue;
                    if (pose==4370 && actor==2 && piece(365.,260.,372.,269.)) continue;
                    if (pose==4374 && actor==0 && piece(84.,265.,85.,270.)) continue;
                    if (pose==4375 && actor==3 && piece(132.,212.,136.5,218.)) continue;
                    if (pose==4377 && actor==3 && piece(192.,286.,201.,292.)) continue;
                    if (pose==4378 && actor==3 && piece(171.,271.,186.,284.))
                        continue;  // The complete inside edge is drawn with the long tip.
                    if (pose==4377 && actor==3 && piece(148.,219.,208.,282.)) {
                        if (slot==3) {
                            // Follow the tapered end of the shaft up to
                            // the ink at the crossing ankle.
                            Outline shin=loop.knots;
                            for (Point& p:shin) if (p.x>204.5 && p.y>278.)
                                p.x=204.5+.75*(p.x-204.5);
                            contour(pen,shin);
                        }
                        continue;
                    }
                    if (pose==4377 && actor==3 && piece(201.,217.,247.,307.) &&
                        std::any_of(loop.knots.begin(),loop.knots.end(),
                                    [](Point p){return p.y>304.;})) {
                        if (slot==3) crossing(pen,loop.knots);
                        continue;
                    }
                    // At a crossing the proximal and distal ends of a
                    // single femur must follow the same knee and hip.
                    if (pose==4366 && actor==0 && piece(152.,284.,154.,286.)) actor=1;
                    if (pose==4366 && actor==0 && piece(133.,252.,152.,278.)) {
                        if (move.amount && neighbour==4381) continue;
                        actor=1;
                    }
                    if (pose==4381 && actor==2 && piece(305.,259.,318.,276.)) actor=1;
                    if (pose==4367 && actor==1 && piece(127.,226.,145.,254.)) actor=0;
                    if (pose==4370 && actor==3 && piece(218.,224.,222.,228.)) actor=1;
                    if (pose==4371 && actor==3 && piece(231.,247.,236.,253.)) actor=1;
                    if (pose==4372 && actor==1 && piece(233.,218.,256.,245.)) actor=3;
                    if (pose==4380 && actor==0 && piece(157.,224.,176.,253.)) actor=3;
                    if (pose==4380 && actor==3 && piece(128.,247.,142.,265.)) actor=0;
                    if (pose==4376 && actor==1 && piece(227.,221.,248.,243.) &&
                        std::any_of(loop.knots.begin(),loop.knots.end(),
                                    [](Point p){return p.y>240.;})) {
                        if (slot==1) contour(pen,separate(loop.knots,false));
                        if (slot==3) hip=&loop.knots;
                        continue;
                    }
                    if (pose==4376 && slot==3 && actor==3 && piece(217.,239.,266.,302.) &&
                        std::any_of(loop.knots.begin(),loop.knots.end(),
                                    [](Point p){return p.y<245.;})) {
                        knee=&loop.knots;
                        continue;
                    }
                    // The first finger crosses behind the near elbow.
                    // Carry it with the other two, including the two
                    // short ends left visible on the following sheet.
                    if (actor==3 && pose==4375 &&
                        (piece(183.,157.,190.,163.) || piece(196.,142.,204.,147.))) actor=1;
                    if (actor==3 && pose==4375 && piece(320.,210.,322.,213.)) actor=2;
                    if (actor==3 && pose==4376 && piece(311.,197.,315.,200.)) actor=2;
                    if (actor==3 && pose==4376 && piece(163.,155.,164.,156.)) actor=0;
                    if (pose==4376 && actor==3 && piece(170.,156.,181.,165.)) continue;
                    if (pose==4376 && actor==0 && piece(168.,156.,185.,174.)) {
                        if (slot==0) {
                            Outline palm;
                            for (Point p:loop.knots) {
                                if (p.x>173.5 && p.x<174.1 && p.y>161. && p.y<162.) {
                                    palm.insert(palm.end(),{{177.8,157.2},{176.5,156.9},
                                        {174.8,157.6},{173.4,160.2},{171.3,162.5}});
                                } else palm.push_back(p);
                            }
                            contour(pen,palm);
                        }
                        continue;
                    }
                    if (actor==3 && pose==4377 &&
                        (piece(166.,144.,174.,159.) || piece(157.,138.,161.,142.))) actor=0;
                    if (pose==4378) {
                        // At the release the small end at the left of
                        // this grip lifts with the nearer hand. The two
                        // slivers below the rear hip stay with the leg.
                        if (actor==2 && piece(280.,185.,283.,190.)) actor=3;
                        if (actor==3 && (piece(268.,173.,276.,181.) ||
                                         piece(272.,164.,284.,173.))) actor=1;
                        if (actor==0 && slot==0 && neighbour==4379 &&
                            piece(92.,121.,107.,162.)) {
                            contour(pen,loop.knots,true);
                            continue;
                        }
                    }
                }
                if (actor!=slot) continue;
                contour(pen,loop.knots);
            }
            if (right && slot==2) {
                if (!proximal || !distal) throw std::runtime_error("Missing far forearm");
                // Remove the old caps at the two sides of the crossing.
                // The near contour clips the shaft once at its moving edge.
                const auto& a=*proximal;
                const auto& b=*distal;
                bool first=pose==4370;
                if (a.size()!=(first?15:34) || b.size()!=(first?15:13))
                    throw std::runtime_error("Unexpected turning arm");
                Outline arm(a.begin(),a.begin()+(first?5:16));
                arm.insert(arm.end(),b.begin()+(first?4:2),b.begin()+13);
                arm.insert(arm.end(),a.begin()+(first?9:20),a.end());
                contour(pen,arm,rightTurn());
            }
            if (hip || knee) {
                if (!hip || !knee) throw std::runtime_error("Incomplete thigh on the crossing");
                femur(pen,separate(*hip,true),*knee);
            }
            if (light) restore(pen);
            else joints(pen);
        }
        // These joint lines remain dark in the photographs. The tiny
        // interruptions in ivory are not openings onto the blue lawn.
        void joints(Brush& pen) const {
            auto seam=[&](Point a,Point b,Point d,double radius){
                pen.band(at(a),at(mix(a,b,2./3.)),at(mix(d,b,2./3.)),at(d),
                         radius*.69,radius,radius,radius*.69);
            };
            if (pose==4370 && slot==2) {
                seam({374,251},{371.3,258.3},{369.1,263.4},1.76);
                seam({363.1,273.4},{365.6,268.7},{368.9,266.6},2.42);
                seam({368.9,263.5},{370.7,265.7},{373.7,268.3},1.66);
            }
            if (pose==4371 && slot==2)
                seam({380.7,264.1},{379.5,266.8},{379.4,271.3},1.81);
            if (pose==4373 && slot==2)
                seam({346.7,206.2},{351.4,205.2},{353.3,202.9},1.99);
            if (pose==4374 && slot==2)
                seam({342.9,218.8},{344.9,217.1},{347.9,215.6},1.59);
            if (pose==4374 && slot==3)
                seam({323,218.6},{325.3,219.5},{328.8,219.1},1.59);
            if (pose==4374 && slot==0)
                seam({81.8,259.1},{84.6,260.3},{87,266.2},2.21);
            if (pose==4375 && slot==1)
                seam({339.6,167.7},{342.8,168.9},{345.2,166.2},1.82);
            if (pose==4375 && slot==3) {
                seam({221.2,332.9},{224.5,332.2},{228,332.6},2.51);
                seam({202.1,346.7},{209.8,343.2},{215,343.9},2.01);
            }
            if (pose==4376 && slot==0) {
                seam({119,182.3},{122.2,185.1},{126,185.5},1.73);
                seam({128.7,185.1},{128.9,192.4},{134,196.1},2.54);
            }
            if (pose==4376 && slot==1) {
                seam({180.4,159.4},{183.6,158.8},{187.6,156.5},1.37);
                seam({270.7,281.1},{272,281.3},{273.5,282.1},1.17);
                seam({206.6,243},{212,241.2},{218,239.6},2.23);
                seam({262.9,262.6},{257.4,270.2},{265.5,277.1},2.6);
            }
            if (pose==4376 && slot==2) {
                seam({304.1,205.9},{306.4,208.5},{309.9,212.4},1.82);
                seam({304.7,212.4},{307.1,213.6},{309.2,214.2},1.53);
            }
            if (pose==4375 && slot==2) {
                seam({315.7,225.1},{318.6,221.1},{319.4,219.6},1.8);
                seam({319.6,228.9},{321.6,226.5},{323.7,223.7},1.59);
            }
            if (pose==4366 && slot==0) {
                seam({108.2,263.4},{109.5,269.5},{113.4,276.9},1.65);
                seam({116.4,261.2},{118.9,267.6},{119.3,273.7},1.55);
            }
            if (pose==4366 && slot==1) {
                seam({135.2,294.6},{142.5,290.8},{150.2,290.9},1.91);
                seam({155.8,285.2},{161.2,286.5},{166.8,288.3},1.68);
                seam({149.2,290.2},{152.3,283.8},{161.2,287.2},1.67);
            }
            if (pose==4377 && slot==3) {
                pen.band(at({210,291.5}),at({216,295.7}),at({224,296.9}),at({231,305}),
                         1.47,2.16,2.1,1.16);
                seam({223,301.6},{226.7,303.5},{231.1,305.2},2.03);
                seam({193.4,287.8},{195.5,288.2},{199.8,290.4},2.2);
            }
            if (pose==4377 && slot==2)
                seam({312.7,189.1},{315.1,187.1},{317.2,185.9},1.49);
            if (pose==4378 && slot==0 && neighbour==4379) {
                seam({105.4,161.1},{104.6,163.3},{104.4,165.6},1.13);
            }
            if (pose==4378 && slot==2) {
                seam({303.9,177.3},{301.7,178.15},{299.1,179.2},1.6);
                seam({295.6,179.4},{294,183.6},{293.8,186.1},1.45);
            }
            if (pose==4378 && slot==3) {
                seam({247.2,154.8},{250.3,155.6},{254.9,158.4},1.95);
                seam({281.5,176.3},{286.4,178.1},{285.2,181.8},1.75);
                seam({284,180.9},{281.2,183.3},{281,186.7},1.21);
                seam({286.8,177.6},{289.4,179.6},{288.5,183.9},1.47);
                seam({166.7,292.6},{167.6,285.1},{174.6,279.4},1.66);
                seam({188.1,258.3},{192.4,261.3},{194.6,258.5},1.92);
            }
            if (pose==4380 && slot==2)
                seam({275.4,199.4},{277.7,198.8},{281.4,198.3},1.7);
            if (pose==4380 && slot==3)
                seam({250.3,195.6},{252.,196.7},{255.5,198.6},1.72);
            if (pose==4381 && slot==2)
                seam({261,210.9},{263,208.3},{267,209.8},1.72);
        }
        // Every radius is in the original camera. Build the exposed
        // ribbons in the same winding as the outer bone loops. Their
        // joins share the existing contour stroke and light coverage.
        void restore(Brush& pen) const {
            auto arc=[&](Point a,Point b,Point c,Point d,double w,double v,double z,double end){
                pen.band(at(a),at(b),at(c),at(d),w,v,z,end,16);
            };
            auto rim=[&](Point a,Point b,Point d,double r,double tip){
                arc(a,mix(a,b,2./3.),mix(d,b,2./3.),d,r,r,tip,tip);
            };
            auto link=[&](Point a,Point b,double r,double z){
                arc(a,mix(a,b,.33),mix(a,b,.67),b,r,r,z,z);
            };
            auto dot=[&](Point a,double rx,double ry,double tilt=0.){
                auto q=at(a);
                Layer restore(pen.c);
                pen.shift(q.x,q.y);pen.rotate(tilt);pen.scale(rx,ry);
                cairo_new_sub_path(pen.c);
                cairo_arc_negative(pen.c,0,0,1,2*pi,0);pen.close();
            };
            switch (pose) {
            case 4366:
                if (slot==0) {
                    rim({107.1,254.6},{106.1,259.5},{109.9,268.1},.58,.72);
                    arc({115.8,258.5},{116.8,260.7},{118.6,264.7},{118.8,266.1},
                        .32,.72,.61,.31);
                    rim({144.4,342.5},{146.3,341.1},{148,342.4},1.07,.61);
                } else if (slot==1) {
                    // The returns of the far toes end at the standing
                    // knee. The second stroke is the darker, shorter one.
                    arc({134.8,295.1},{135.7,290.7},{142.4,289.7},{149.7,289.2},
                        .49,.74,.78,.33);
                    arc({138.6,294.8},{142.1,293.4},{147.1,291.8},{152.8,292},
                        .56,1.24,.86,.23);
                    if (move.amount) {
                        rim({202.6,202.5},{200.3,208.6},{196.7,215.6},1.21,1.05);
                        if (neighbour==4381) {
                            arc({126.6,241.7},{138.6,253.2},{148.3,267.1},{155.9,285.3},
                                1.23,1.87,1.64,1.26);
                            rim({156,285.3},{152,288.4},{148.5,290.2},1.19,.77);
                            dot({155.5,285.4},1.8,1.61,21);
                        }
                    }
                    if (!move.amount || neighbour!=4381)
                        arc({148.6,271.8},{151.8,277.8},{151.4,282.1},{153.1,285.5},
                            .42,.66,.44,.4);
                    rim({152.9,285.2},{152.,288.1},{149.1,289.5},.47,.57);
                    if (move.amount)
                        rim({155.4,285.5},{160.,284.9},{164.6,287.6},.97,.78);
                } else if (slot==2 && move.amount) {
                    link({296.6,237.4},{300.7,249.3},1.14,1.43);
                }
                break;
            case 4367:
                if (slot==0) {
                    link({142.2,250.3},{145.2,256.1},1.32,1.23);
                    rim({109.4,240.5},{110.8,244.6},{112.7,250.8},.43,.66);
                    rim({161.3,341.4},{165.1,340.9},{169.4,343.5},.89,.54);
                }
                break;
            case 4368:
                if (slot==0) {
                    // The first part of the upper two toe strokes is
                    // fainter than the underside but survives the repeat.
                    arc({167,341.3},{170.3,341.9},{174.2,345.1},{177.9,349.5},
                        .28,.96,1.14,.75);
                    arc({175.6,343.6},{178.1,344.1},{180.6,345.3},{182.8,347.3},
                        .16,.62,.88,.65);
                    arc({163.4,346.1},{166.1,347.3},{170.5,349.1},{174.2,350.1},
                        .33,.76,.6,.26);
                    rim({107,240.3},{108.3,244.2},{108.2,249.7},.62,.34);
                } else if (slot==1 && move.amount) {
                    link({151.4,261.1},{151.7,270.8},1.49,1.02);
                }
                break;
            case 4369:
                // The narrow ray between the long edges carries less
                // light. It fades before the dark bend at the very tip.
                if (slot==0) {
                    arc({162.8,328.9},{165.7,332.7},{169.1,334.1},{172.6,337.9},
                        .19,.69,.74,.32);
                } else if (slot==1 && move.amount) {
                    rim({235.4,233.9},{241.2,235.6},{248.7,236.3},1.24,1.07);
                }
                break;
            case 4370:
                if (slot==2) {
                    // A broad, tilted heel rolls under two short ankle
                    // pieces. Keep the dark recess at its upper edge.
                    contour(pen,{{362.4,268.8},{359.1,272.6},{359.9,276.2},
                                 {364.7,276.9},{368.1,274.5},{366.5,271.7}});
                    contour(pen,{{368.7,261.1},{365.6,264.5},{366.8,267.7},
                                 {371.3,270.2},{372.7,269.2},{370.3,265.8}});
                    arc({375.8,246.8},{374,250.2},{371.7,253.7},{370.2,256.1},
                        .86,.68,.81,.22);
                    arc({372.7,260.1},{374.3,255.4},{377.1,252.8},{378.3,251.1},
                        .57,.85,.72,.14);
                } else if (slot==1 && move.amount) {
                    rim({237.2,212.5},{233.9,218.2},{230.3,225.7},1.11,1.16);
                    rim({222.5,226.2},{230,224.8},{239.,228.2},.9,1.39);
                }
                break;
            case 4371:
                if (slot==2) {
                    arc({381.2,262.5},{380.4,264.2},{379.3,266.1},{378.9,267.5},
                        1.39,1.02,.91,.45);
                    arc({367.7,284.9},{369.5,287.5},{373,288.1},{375.1,287.8},
                        .39,1.05,.73,.41);
                } else if (slot==1 && move.amount) {
                    link({140.,154.9},{150.7,143.5},1.06,1.43);
                    rim({253,215.8},{249.6,226.6},{248.4,233.2},1.13,1.03);
                }
                break;
            case 4372:
                if (slot==3)
                    link({231.8,245.2},{237.5,239.8},1.66,1.68);
                break;
            case 4373:
                if (slot==0) {
                    rim({108,294.7},{110.2,295.3},{111.1,297.5},.82,.68);
                    rim({115.7,298.7},{121.2,296.6},{127,299.6},.54,.86);
                    rim({114.7,302.1},{122.1,303},{126.7,300.1},.78,.56);
                } else if (slot==2) {
                    arc({337.8,211.2},{340.2,213.9},{343.6,219.7},{345.4,220.7},
                        .96,.75,.61,.23);
                }
                break;
            case 4374:
                if (slot==0) {
                    // Three separate downward strokes on the lifted foot.
                    arc({84.7,261.7},{84.5,268.9},{84,277.9},{84.6,282.1},
                        .34,.66,.51,.56);
                    dot({84.6,282.1},.57,.63,-8);
                    arc({81.6,279.1},{81.8,281.6},{81.7,282.8},{82.2,283.1},
                        .54,.8,.59,.19);
                    link({127.6,210.5},{129.9,213.2},1.07,.58);
                } else if (slot==1) {
                    rim({155.6,176.8},{157.1,175.1},{159.9,173.8},.7,.78);
                } else if (slot==2) {
                    rim({342.7,217.6},{344.4,217.9},{345.3,220.7},.69,.48);
                } else if (slot==3) {
                    rim({324.8,221.9},{326.2,221.5},{328.7,220.6},.76,.97);
                }
                break;
            case 4375:
                if (slot==0) {
                    // The wedge at the little end of the lower wrist
                    // remains divided from the finger beside it.
                    rim({127.7,200.4},{128.8,201.6},{130.9,202.5},.75,.48);
                } else if (slot==2) {
                    // The short curl belongs to the right clasp. Both
                    // ends of the dark crease below it remain visible.
                    arc({329.6,212.8},{330.8,206.4},{334.1,205.4},{335.9,210.8},
                        .6,.54,1.14,.6);
                    dot({335.9,210.6},.64,.79,-30);
                    rim({334.7,208.6},{336.4,206.5},{338.6,205.2},.54,.8);
                    rim({321.1,212.3},{321.5,211.8},{323.1,213.4},.59,.99);
                } else if (slot==3) {
                    contour(pen,{{227.4,329.3},{225.9,330.3},{225.5,332.7},
                                 {226.2,334.9},{228.8,334.4},{230.5,331.5},{229.7,329.7}});
                    rim({316.2,212.2},{317.1,214.9},{319.4,215.6},.69,.84);
                    rim({131.1,205.6},{126.6,209.1},{125.2,212.7},.74,.52);
                    // Positive winding leaves the oblique finger crease open.
                    contour(pen,{{135.5,212.3},{135.8,212.8},{134.2,214.5},{130.1,218.2},
                                 {128.6,218.5},{129.5,217.4},{132.3,214.8}});
                } else {
                    rim({186.7,157.3},{189.5,153.8},{191.7,151.4},.85,.84);
                    rim({332.2,173.6},{330.1,176.8},{327.4,179.4},.43,.73);
                    if (move.amount && neighbour==4376)
                        rim({271.5,239.2},{268.4,243.7},{264.7,249.7},1.65,1.05);
                    if (move.amount && neighbour==4374) {
                        arc({212.8,212.5},{218.4,216.4},{220.6,227.4},{222.1,234},
                            .85,1.32,1.25,1.39);
                        rim({208.4,233.9},{214,234.4},{222.1,234},1.37,1.38);
                        dot({222,233.6},1.62,1.84,-18);
                    }
                }
                break;
            case 4376:
                if (slot==0) {
                    // The long left arm passes behind the nearer arm,
                    // which uncovers part of it on the way into the pose.
                    if (move.amount)
                        rim({161,153.2},{167,158.5},{175.2,159.4},1.26,.76);
                    else link({161,153.3},{164.9,156.3},1.31,.69);
                    rim({181.8,159.6},{183.2,158.3},{184.9,157.9},1.14,.68);
                    dot({184.9,157.9},.65,.67);
                    // Lower grip. Preserve the ink gap at the wrist,
                    // then turn down into the two knuckles.
                    link({118.4,181.5},{121.6,184.1},1.15,.87);
                    rim({122.2,187.9},{124.2,183.8},{129.7,185.1},.61,.85);
                    dot({121.35,183.9},.85,.82,33);
                    dot({123.7,186.2},.91,.73,-29);
                    rim({127.3,189.4},{128.7,193.8},{129.3,195.8},1.,.83);
                    rim({132.8,191.6},{133.4,194.4},{135.9,196.5},.82,.91);
                } else if (slot==3) {
                    rim({311.4,201.6},{308.2,200.5},{306.8,198.8},.87,.46);
                } else if (slot==1) {
                    // The toe is behind the central pelvis. Only the
                    // wedge below the saddle shows in this exposure.
                    contour(pen,{{215.3,236.6},{213.8,238.5},{213.7,241.3},
                                 {215.1,242.1},{219.7,240.3},{219.1,238.8}});
                    dot({208.8,242.1},1.99,1.04,-37);
                    if (move.amount && neighbour==4377) {
                        // The near hip has turned away from the shin.
                        // Show its newly exposed section behind the hip.
                        rim({218.6,204.6},{225.2,216.1},{240.2,228.6},1.52,1.79);
                        rim({239.3,229.5},{231.4,232.4},{221.6,236.2},1.4,.95);
                        rim({224.2,235.6},{219,236.8},{215,239.9},.72,1.21);
                        rim({268.5,252.4},{264.6,258.2},{263.4,262.1},1.46,1.49);
                    }
                } else if (slot==2) {
                    rim({371.9,247.4},{372,251.4},{372.1,253.9},1.15,.85);
                    rim({322.9,196.4},{320.1,198.1},{318.3,197.7},.68,.62);
                }
                break;
            case 4377:
                if (slot==0) {
                    if (move.amount)
                        link({158.1,139.8},{169.2,146.7},1.21,1.);
                    else link({158.1,139.8},{161.2,142.2},1.29,.72);
                    rim({172.4,149.3},{172.2,152.1},{171.5,154.9},1.,.48);
                    rim({109.8,170.1},{111.2,172.7},{113.6,173.6},.93,.6);
                    rim({112.9,176.5},{115.9,173.4},{118,174.5},.71,.59);
                } else if (slot==1) {
                    // The innermost foot goes behind the near thigh.
                    rim({254.4,235.4},{251.4,236.5},{249.4,237},.95,.81);
                    rim({245.8,238.2},{242.2,239.5},{238.3,240},1.25,.77);
                } else if (slot==2) {
                    rim({310.1,189.1},{312.1,188.2},{313.9,186.8},.63,.68);
                } else if (slot==3) {
                    // A narrow grazing edge rises to the outside of
                    // the ankle. The broader return is a separate line.
                    contour(pen,{{194.2,286.1},{192.4,286.6},{191.9,287.7},
                                 {192.9,289.1},{194.3,288.9},{195.1,287.1}});
                    contour(pen,{{197.6,288.1},{196.9,289.3},{197.8,290.5},
                                 {199.8,291.3},{200.9,290.4},{200.4,289.2}});
                    arc({183.4,306.2},{185.8,302.0},{189.7,298.9},{192.9,295.7},
                        .42,.43,.35,.29);
                    arc({185.96,312.9},{184.48,316.6},{184.37,324.1},{181.8,325.2},
                        .4,.43,.39,.49);
                    arc({214,293.55},{215.4,293.85},{217.7,294.85},{219.95,295.6},
                        .17,1.15,.89,.11);
                    arc({227.9,301.1},{229.7,302.6},{231.2,304.1},{232.6,305.35},
                        .21,.49,.84,.56);
                    arc({225.1,303.7},{226.5,304.45},{230.3,305.8},{232.8,305.6},
                        .73,.64,.54,.49);
                    dot({232.6,305.43},.58,.58);
                    rim({296.2,189.2},{298.9,187.4},{300.3,189.5},.81,.49);
                }
                break;
            case 4378:
                if (slot==0) {
                    // The luminous shaft narrows below the elbow but
                    // remains visible on both sides of the turn.
                    auto arm=[&](Point p){return neighbour==4379 ? forearm(p) : at(p);};
                    pen.band(arm({98.25,144.1}),arm({98.6,149.6}),
                             arm({101.3,154.3}),arm({104.2,158.8}),.48,.87,.85,.5);
                } else if (slot==3) {
                    arc({281,187.1},{280.9,184.9},{281.9,182.4},{284.8,181.2},
                        .58,.52,.54,.86);
                    // At the near ankle the two tips fan out. Keep the
                    // dark oblique stripe running right up to the turn.
                    rim({194,299.5},{201.5,304.1},{206.3,311.5},.86,.75);
                    dot({194.1,299.6},.84,.76,24);
                    rim({200.4,309.1},{204.1,311.6},{206.4,311.6},.92,.69);
                    dot({206.1,311.5},.93,.78,26);
                    dot({183.5,262.9},1.34,1.07,-23);
                    dot({192.6,261.7},1.68,1.38,16);
                    arc({171.2,279.1},{176.4,272.9},{181.,269.8},{184.6,267.4},
                        .64,.91,.82,.35);
                    arc({169.6,288.2},{173.6,279.8},{181.5,273.4},{185.7,271.4},
                        .48,.82,.72,.41);
                }
                break;
            case 4379:
                if (slot==0) {
                    rim({112.9,165.7},{113.4,170.4},{114,172.8},1.03,.74);
                    rim({128.7,259.8},{129.2,261.1},{130,262.1},1.1,.53);
                }
                break;
            case 4380:
                if (slot==0) {
                    rim({143.4,254.5},{144.2,258.8},{141.2,261.3},.82,.79);
                    rim({131.1,279.6},{130.5,281.2},{129.7,283.8},1.,.86);
                    if (move.amount) {
                        rim({117.3,233.9},{120.4,241.1},{130.2,249.8},1.42,1.19);
                        rim({136.5,261.3},{134.1,266.7},{131.8,271.7},1.22,.9);
                    }
                } else if (slot==3) {
                    link({173.8,250.2},{176.7,254.7},1.14,1.15);
                } else if (slot==1 && move.amount) {
                    rim({280.8,204.5},{274.8,210.2},{272.7,219.5},.96,1.39);
                    rim({325.1,245.1},{322.3,248.2},{323.2,254.2},1.1,.84);
                }
                break;
            case 4381:
                if (slot==0) {
                    // The narrow return inside the lifted shin is
                    // distinct from the bright leg that travels in front.
                    arc({121.6,243.6},{124.2,251.4},{127.6,258.8},{131.7,264.1},
                        .16,.99,.86,.84);
                    dot({131.4,263.6},1.04,1.61,-31);
                } else if (slot==1 && move.amount) {
                    rim({289.8,237.6},{296,246.8},{309.1,264.6},1.26,.91);
                    rim({314.1,272.3},{309,278.2},{302.4,277.6},1.28,1.33);
                }
                break;
            default:break;
            }
        }
    };

    bool ring(cairo_t* c,const Cue& cue) const {
        int n=cue.drawing;
        const int a=sheet(pages,n),b=sheet(pages,n+1);
        const double t=pages[n].pose==pages[n+1].pose?0.:cue.phase();
        if (!(t>.5 ? b : a)) return false;
        // Retain the established uncovering order of the socket, the
        // two nearer shoulder blades and the adjacent crossing wrists.
        bool next=t>.5 || (t==.5 && a==4372 && b==4373);
        if (t>0.) {
            if ((a==4368 && b==4369) || (a==4374 && b==4375) ||
                (a==4381 && b==4380)) next=true;
            if ((a==4369 && b==4368) || (a==4375 && b==4374) ||
                (a==4380 && b==4381)) next=false;
        }
        const int key=next?n+1:n, other=next?n:n+1;
        const auto& drawing=pages.pose(key);
        Layer save(c);Brush pen(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
        enum Pass { base,stroke,light };
        constexpr int order[]={1,2,0,3};
        auto part=[&](int slot,Pass pass){
            Step step(pages,key,other,slot,next?1.-t:t);
            auto lightBone=[&](){
                illuminate(pen,mix(step.move.from[0],step.move.to[0],step.move.amount));
            };
            if (pass==base && step.behind(pen,drawing.ivory)) {
                pen.color(0x0a0820);
                cairo_set_line_width(c,1.9);
                cairo_stroke_preserve(c);
                lightBone();
            }
            step.draw(pen,pass==base?drawing.ink:drawing.ivory,pass!=base);
            if (pass==base) pen.fill(0x0a0820);
            else if (pass==stroke) pen.stroke(1.9,0x0a0820);
            else lightBone();
        };
        if (t>0.) {
            for (int slot:order) for (Pass p:{base,stroke,light}) part(slot,p);
        } else {
            for (Pass p:{base,stroke,light}) for (int slot:order) part(slot,p);
        }
        return true;
    }
public:
    void paint(cairo_t* c,const Cue& cue)const{
        if (ring(c,cue)) return;
        const int n=cue.drawing;
        const double t=cue.phase();
        const bool rising=n==4341 && t>.5;
        const bool falling=(n==4342 || n==4343) && t>0. && t<=.5;
        if(!rising && !falling){
            Dancers::paint(c,cue);
            return;
        }
        const int key=rising?n+1:n,other=rising?n:n+1;
        const double phase=rising?1.-t:t;
        const auto& page=pages[key];
        const auto& pose=pages.pose(key);
        Layer layer(c);
        Brush pen(c);
        for(int slot:{1,2,0,3}){
            Motion move(pages,key,other,identity(slot,page),phase);
            Motion warp(pages,other,key,identity(slot,pages[other]),1.-phase);
            const auto& adjacent=pages.pose(other);
            trace(pen,pose.ink,slot,page,move,adjacent.ink,pages[other],warp,n==4343);
            pen.fill(0x0a0820);
            trace(pen,pose.ivory,slot,page,move,adjacent.ivory,pages[other],warp,n==4343);
            pen.color(0x0a0820);
            cairo_set_line_width(c,1.9);
            cairo_stroke_preserve(c);
            illuminate(pen,mix(move.from[0],move.to[0],phase));
        }
    }
};
} // namespace quartet

#define Dancers HighStep
#define Stage ReflectingTablet
#include "../../films/skeleton-dance/windows/w18/program.hpp"
#undef Dancers
#ifndef PLAYPHRASEME_EMPTY
#undef Stage
#endif
