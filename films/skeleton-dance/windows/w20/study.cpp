// Contact and feature studies with either figure removed. No background.
#include "figures.hpp"
#include <iostream>
#include <cstdio>
#include <unistd.h>

int main(int argc, char** argv) try {
    using namespace balance;
    if (argc != 4 || isatty(fileno(stdout)))
        throw std::invalid_argument("study SCALE VISIBLE LIT < slots.txt > test.bgra");
    int scale = std::stoi(argv[1]), visible = std::stoi(argv[2]), lit = std::stoi(argv[3]);
    if (scale < 1 || scale > 6 || visible < 1 || visible > 3 || (lit != 0 && lit != 1))
        throw std::invalid_argument("Use scale 1–6, visibility 1–3 and lighting 0 or 1");
    std::array<int, stop-first+1> times{};
    for (int& n : times)
        if (!(std::cin >> n)) throw std::invalid_argument("Incomplete slot table");
    playphraseme::Clock<stop-first+1> clock(times, first, 12197);
    Sheet sheet(488*scale, 360*scale);
    Pair pair;
    cairo_scale(sheet.ctx, scale, scale);
    int slot;
    while (std::cin >> slot) {
        cairo_set_source_rgb(sheet.ctx, .38, .38, .38);
        cairo_paint(sheet.ctx);
        pair.paint(sheet.ctx, clock.sample(slot), times, visible, !lit);
        size_t size = 4u * sheet.width * sheet.height;
        if (std::fwrite(sheet.data(), 1, size, stdout) != size)
            throw std::runtime_error("Short study output");
    }
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
