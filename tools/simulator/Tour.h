#pragma once
#include "Scene.h"
inline void tour(demo::Scene &g, int i) {
    if (i == 0)
        for (int j = 0; j < 190; j++)
            g.step(25);
    if (i == 71) {
        g.action();
        g.mode();
    }
    if (i == 115)
        g.mode();
    if (i > 72)
        g.tilt(.6f * sinf(i * .11f), 0);
}
