#pragma once
#include "../../../../engine/scene.hpp"

namespace overture {
using namespace playphraseme;

// Ink shapes for the credits only. The tall cut in the composer's name,
// the broad sloping cut over the rule and the little inscription along
// the bottom all use different pen widths. Each box includes the serifs.
// No layout engine: even successive letters have their own baselines.
struct Capitals : Brush {
    using Brush::Brush;

    struct Letter {
        char mark;
        double left,top,right,bottom;
    };
    enum Cut { publisher, heading, italic, wide, tall, small, fine };

    void word(Cut cut,std::initializer_list<Letter> letters) {
        Layer wordLayer(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        for (const auto& letter : letters) {
            Layer impression(c);
            const auto [symbol,x,y,r,bottom]=letter;
            if(cut==publisher) {
                cairo_rectangle(c,x-2,y-2,r-x+4,bottom-y+4);
                cairo_clip(c);
            }
            {
                Layer glyph(c);
                shift(x,y);
                scale((r-x)/10.,(bottom-y)/10.);
                if (cut==italic) {
                    cairo_matrix_t slant;
                    cairo_matrix_init(&slant,1,0,-.315*(bottom-y)/(r-x),1,0,0);
                    cairo_transform(c,&slant);
                }
                glyphPath(symbol,cut);
            }
            if(cut==publisher) {
                // The top line is impressed with a lighter cut than the
                // two credit labels. Trim both sides of each stroke in
                // camera units before exposing it on the plate.
                cairo_push_group(c);
                cairo_fill_preserve(c);
                cairo_set_operator(c,CAIRO_OPERATOR_CLEAR);
                cairo_set_line_width(c,.29);
                cairo_stroke(c);
                cairo_pop_group_to_source(c);
                cairo_paint(c);
            } else cairo_fill(c);
        }
    }

    void glyphPath(char symbol,Cut cut) {
        const bool heavy=cut==wide||cut==tall;
        const bool narrow=cut==tall;
        const bool slope=cut==italic;
        const bool tiny=cut==small||cut==fine;
        const double foot=tiny?1.32:(heavy?1.07:.98);
        const double stem=tiny?3.34:(heavy?3.67:3.04);
        const double light=tiny?1.64:(heavy?1.21:1.08);
        const double width=tiny?2.02:(heavy?2.25:2.04);
        const double thin=tiny?1.55:(heavy?1.16:1.04);
        const double lower=10-foot;
        switch(symbol) {
        case 'A':
            poly({{0,lower},{1.1,lower},{5.06,-.15},{5.53,-.15},
                  {9,lower},{10,lower},{10,10},{5.81,10},{5.81,lower},
                  {6.79,lower},{6.06,7.28},{3.1,7.28},
                  {2.3,lower},{3.32,lower},{3.32,10},{0,10}});
            poly({{3.56,5.84},{4.77,3.08},{5.74,5.84}});
            break;
        case 'B':
            move(.04,.03);line(5.93,.03);
            curve(9.71,.03,10.88,3,8.11,4.71);
            curve(11.81,6.38,9.94,10,6.21,10);
            line(0,10);line(0,lower);line(1.13,lower-.34);
            line(1.13,foot+.34); line(0,foot); close();
            move(stem,1.29);curve(7.98,.37,8.42,4.97,stem,4.11);close();
            move(stem,5.47);curve(8.67,4.88,8.74,9.54,stem,8.71);close();
            break;
        case 'C':
            move(9.8,1.3);
            curve(6.3,-1.5,.18,.03,.07,5.06);
            curve(-.17,10.61,6.47,10.91,9.94,8.67);
            line(9.98,6.7);line(9.47,6.64);
            curve(8.16,10.27,width,9.6,width,5.05);
            curve(width,.53,8.6,-.25,9.04,4.15);
            line(9.7,4.15);close();break;
        case 'D':
            move(0,0);line(5.1,.01);
            curve(11.83,0,11.6,9.95,5.28,10.01);
            line(.08,10);line(.08,lower);line(1.12,lower-.36);
            line(1.12,foot+.36);line(.01,foot);close();
            move(stem,foot+.19);
            curve(9.24,.17,9.02,9.77,stem,lower-.23);close();break;
        case 'E':
            poly({{0,0},{9.84,0},{9.84,2.92},{8.94,2.92},{8.51,foot+.4},
                  {stem,foot+.4},{stem,4.17},{6.64,4.17},{7.31,3.82},
                  {7.76,3.82},{7.76,6.04},{7.29,6.04},{6.78,5.63},
                  {stem,5.63},{stem,lower-.38},{8.58,lower-.38},{9.24,7.22},
                  {10,7.22},{9.87,10},{0,10},{0,lower},{.96,lower-.23},
                  {.96,foot+.16},{0,foot}});
            break;
        case 'G':
            move(9.54,3.59);line(8.65,3.59);
            curve(8.15,.39,width,.07,width,5.2);
            curve(width,9.13,6.93,10.84,7.13,7.42);
            line(7.13,6.04);line(5.61,6.04);line(5.61,4.89);
            line(10,4.86);line(10,5.95);line(9.52,6.1);
            line(9.52,8.58);curve(5.97,11.41,.03,9.88,.03,5.21);
            curve(.03,.42,5.24,-1.49,9.58,1.26);close();break;
        case 'H':
            poly({{0,0},{4,0},{4,foot},{3.17,foot+.12},{3.17,4.16},
                  {6.91,4.16},{6.91,foot+.12},{6.08,foot},{6.08,0},{10,0},
                  {10,foot},{9.11,foot+.18},{9.11,lower-.26},{10,lower},
                  {10,10},{6,10},{6,lower},{6.91,lower-.23},{6.91,5.8},
                  {3.17,5.8},{3.17,lower-.23},{4,lower},{4,10},{0,10},
                  {0,lower},{1,lower-.14},{1,foot+.18},{0,foot}});
            break;
        case 'I':
            poly({{0,0},{10,0},{9.84,foot},{7.24,foot+.32},{7.24,lower-.4},
                  {10,lower},{10,10},{0,10},{0,lower},{2.77,lower-.4},
                  {2.77,foot+.28},{0,foot}});
            break;
        case 'K':
            move(0,0);line(4.06,0);line(4.06,foot);line(3.03,foot+.11);
            line(3.03,4.34);line(6.38,foot);line(5.62,foot);
            line(5.62,.02);line(9.44,.02);line(9.44,foot);line(8.57,foot);
            line(5.28,4.03);curve(7.46,7.41,8.38,9.04,9.84,7.57);
            line(10,8.65);curve(8.64,11.32,6.73,9.9,5.52,8.17);
            line(3.88,5.41);line(3.04,6.19);line(3.04,lower-.23);
            line(4.16,lower);line(4.16,10);line(0,10);line(0,lower);
            line(.94,lower-.25);line(.94,foot+.3);line(0,foot);close();break;
        case 'L':
            poly({{0,0},{6.27,0},{6.27,foot},{4.45,foot+.4},
                  {4.45,lower-.3},{8.39,lower-.3},{8.93,7},{10,7},{9.92,10},
                  {0,10},{0,lower},{1.51,lower-.3},{1.51,foot+.4},{0,foot}});
            break;
        case 'M':
            poly({{0,lower},{.9,lower-.16},{1.08,-.21},{5.42,6.04},
                  {9.24,-.08},{9.31,lower-.21},{10,lower},{10,10},
                  {6.46,10},{6.46,lower},{7.1,lower-.18},{7.1,4.97},
                  {4.95,9.31},{2.21,4.96},{2.21,lower-.22},
                  {2.93,lower},{2.93,10},{0,10}});
            break;
        case 'N':
            poly({{0,lower},{1.01,lower-.29},{1.01,-.32},
                  {8.92-light,narrow?6.11:5.96},{8.92-light,foot+.25},
                  {6.45,foot},{6.45,0},{10,0},{10,foot},{8.99,foot+.25},
                  {8.99,10.29},{1.04+light,4.03},{1.04+light,lower-.23},
                  {3.69,lower},{3.69,10},{0,10}});
            break;
        case 'O':
            if (slope) {
                move(3.97,-.06);
                curve(10.4,-.23,12.98,10,6.18,10.02);
                curve(-.53,10.14,-2.98,.1,3.97,-.06);close();
                move(3.93,thin);
                curve(7.94,thin-.18,10.06,9.02,6.07,9);
                curve(2.26,9.07,-.1,thin+.15,3.93,thin);close();
            } else {
                move(4.97,-.06);
                curve(11.67,-.17,11.67,10.03,5.02,10.03);
                curve(-1.66,10.03,-1.66,.12,4.97,-.06);close();
                move(4.91,thin);
                curve(8.78,thin-.11,9.25,10-thin,5.22,10-thin);
                curve(1.19,10-thin,1.03,thin+.16,4.91,thin);close();
            }
            break;
        case 'P':
            move(.12,.03);line(5.68,.03);
            curve(11.59,.03,11.26,6.85,stem,6.16);
            line(stem,lower-.22);line(4.82,lower);line(4.82,10);
            line(.12,10);line(.12,lower);line(1.22,lower-.16);
            line(1.22,foot+.28);line(.12,foot);close();
            move(stem,foot+.14);curve(8.31,.09,8.55,5.63,stem,4.87);close();
            break;
        case 'R': {
            const double a=narrow?3.68:3;
            move(.1,.01);line(4.71,0);
            curve(9.03,-.03,9.56,3.69,6.14,5.33);
            if (narrow) {
                curve(7.25,6.06,7.65,8.77,9.83,8.79);
                line(10,9.95);line(7.48,10);
                curve(5.81,9.8,5.15,6,a,6.06);
            } else {
                curve(7.61,5.8,8.42,8.93,10,8.14);
                line(9.86,9.12);
                curve(7.44,12.66,6.23,5.68,a,5.94);
            }
            line(a,lower-.16);line(a+1,lower);line(a+1,10);line(.19,10);
            line(.19,lower);line(1.09,lower-.18);line(1.09,foot+.14);
            line(.1,foot);close();
            move(a,foot+.15);curve(6.56,.2,7.19,5.04,a,4.55);close();
            break;
        }
        case 'S':
            move(9.09,3);curve(8.56,.89,2.39,.51,2.13,2.54);
            curve(1.87,4.41,9.98,2.74,9.91,6.91);
            curve(9.79,10.46,4.5,10.85,1.22,9.16);
            line(.07,9.66);line(.07,6.4);line(.81,6.49);
            curve(1.77,9.39,7.85,9.23,7.87,7.31);
            curve(7.86,5.11,.13,7.07,.21,3.02);
            curve(.28,-.82,6.49,-.68,9.74,1.17);
            line(9.81,3.3);close();break;
        case 'T':
            poly({{0,0},{10,0},{10,3.11},{9.15,3.11},{8.57,foot+.36},
                  {6.18,foot+.36},{6.18,lower-.21},{7.58,lower},{7.58,10},
                  {2.39,10},{2.39,lower},{3.75,lower-.17},{3.75,foot+.32},
                  {1.47,foot+.32},{.98,3.11},{0,3.11}});
            break;
        case 'U':
            move(.12,0);line(4.08,0);line(4.08,foot);line(3.14,foot+.29);
            line(3.14,6);curve(3.14,9.88,7.61,9.83,7.61,5.82);
            line(7.61,foot+.32);line(6.61,foot);line(6.61,0);
            line(10,0);line(10,foot);line(9.16,foot+.29);
            if (heavy) {
                line(9.18,7);curve(9.2,8.38,9.4,9.3,9.61,9.92);
                curve(8.82,10,8.09,9.25,7.54,8.01);
            } else line(9.16,6);
            curve(8.15,11.61,.93,10.65,.93,6.16);
            line(.93,foot+.29);line(.12,foot);close();break;
        case 'W':
            poly({{0,0},{3.32,0},{3.32,foot},{2.57,foot},
                  {3.9,5.28},{5.1,-.04},{7.02,5.5},{8.23,foot},
                  {7.58,foot},{7.58,0},{10,0},{10,foot},{9.29,foot+.22},
                  {7.06,10.02},{6.67,10.02},{4.87,4.4},{3.51,9.92},
                  {3.1,9.92},{.7,foot+.21},{0,foot}});
            break;
        case 'X':
            poly({{.19,0},{3.32,0},{3.34,.78},{5.32,3.47},{7.31,.74},
                  {7.07,0},{9.73,0},{9.73,foot},{8.8,foot},{6.06,4.64},
                  {9.31,lower},{10,lower},{10,10},{6.93,10},{6.92,lower},
                  {4.62,6.07},{2.28,lower},{2.86,10},{.19,10},{.19,lower},
                  {.93,lower},{3.92,5.07},{.81,foot},{.19,foot}});
            break;
        case 'Y':
            poly({{0,0},{4.21,0},{4.21,foot},{3.6,foot},
                  {5.55,4.42},{7.82,foot},{6.97,foot},{6.97,0},
                  {10,0},{10,foot},{9.2,foot},{6.22,cut==fine?6.86:6.1},
                  {6.22,lower-.27},{7.25,lower},{7.25,10},{2.98,10},
                  {2.98,lower},{4.08,lower-.27},{4.08,6.22},{.81,foot},{0,foot}});
            break;
        case '.': oval(5,5,4.27,5,-18); break;
        default: throw std::logic_error("Unknown mark on opening card");
        }
    }
};
} // namespace overture
