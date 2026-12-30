// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include "Tour.h"
#include <filesystem>
#include <fstream>
#include <vector>
#include <iostream>
using namespace demo;
int main(int argc, char **argv) {
    Scene game;
    if (!game.begin())
        return 1;
    bool save = argc > 1;
    if (save)
        std::filesystem::create_directories(argv[1]);
    std::vector<Color> screen(W * H + 2);
    screen.front() = screen.back() = 0xac57;
    uint32_t old = 0;
    int changes = 0;
    for (int i = 0; i < 160; i++) {
        tour(game, i);
        for (int j = 0; j < 2; j++) {
            game.step(25);
            game.draw({screen.data() + 1, 0, W / 2});
            game.draw({screen.data() + 1, W / 2, W});
        }
        if (!game.valid() || screen.front() != 0xac57 || screen.back() != 0xac57) {
            std::cerr << "Invariant failed at " << i;
            return 2;
        }
        uint32_t sum = 0;
        for (auto p : screen)
            sum = sum * 31u + p;
        if (old != sum)
            changes++;
        old = sum;
        if (save) {
            char name[32];
            std::snprintf(name, sizeof name, "frame%03d.ppm", i);
            std::ofstream f(std::filesystem::path(argv[1]) / name, std::ios::binary);
            f << "P6\n240 135\n255\n";
            for (int k = 1; k <= W * H; k++) {
                auto p = screen[k];
                f.put((p >> 11) * 255 / 31);
                f.put(((p >> 5) & 63) * 255 / 63);
                f.put((p & 31) * 255 / 31);
            }
            if (!f)
                return 3;
        }
    }
    std::cout << changes << " changed frames, final checksum " << old << "\n";
    return changes > 20 ? 0 : 4;
}
