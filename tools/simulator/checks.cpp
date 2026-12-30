// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <iostream>
using namespace demo;
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            std::cerr << "Failed at " << __LINE__ << ": " << #test << "\n";                                  \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
int main() {
    Scene g;
    CHECK(g.begin());

    for (int model = 0; model < 4; model++) {
        for (int k = 0; k < 260; k++) {
            g.tilt(.7f * sinf(.031f * k), 0);
            g.step(25);
            CHECK(g.valid());
        }
        int peak = 0;
        for (int y = 4; y < 48; y++)
            peak = std::max(peak, std::abs(int(g.vy[y * Scene::nx + 40])));
        CHECK(peak > 20);
        g.action();
        g.mode();
    }
    std::cout << "WindTunnel checks passed\n";
}
