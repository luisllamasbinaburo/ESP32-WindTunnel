// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include "Engine.h"
namespace demo {
// The opposite populations trade places across each fluid link. This
// "swap" streaming scheme needs only one lattice, including bounce-back.
struct Scene : Controls {
    static constexpr int nx = 100, ny = 52, N = nx * ny, Q = 16384;
    struct Cell {
        int16_t f[9];
    };
    // Smaller blocks reduce heap fragmentation pressure on the original StickC Plus.
    struct Lattice {
        static constexpr int pageSize = N / 4;
        Buffer<Cell, pageSize> pages[4];
        bool alloc() {
            for (auto &page : pages)
                if (!page.alloc()) return false;
            return true;
        }
        Cell &operator[](int i) { return pages[i / pageSize][i % pageSize]; }
    } grid;
    Buffer<int16_t, N> vx, vy, rho;
    Buffer<uint8_t, N> wall;
    Buffer<Color, N> pixels;
    struct Speck {
        float x, y, px, py;
    };
    Speck tracers[310];
    Rng rng;
    int body = 0, field = 0, angle = 0, tick = 0;
    bool stable = true;
    static constexpr int dx[9] = {0, 1, 0, 1, -1, -1, 0, -1, 1};
    static constexpr int dy[9] = {0, 0, 1, 1, 1, 0, -1, -1, -1};
    void equilibrium(Cell &a, float r, float u, float v, float rate) {
        float k = 1 - 1.5f * (u * u + v * v);
        int total = 0;
        for (int j = 1; j <= 4; j++) {
            float p = 3 * (dx[j] * u + dy[j] * v);
            float w = r * (j < 3 ? 1.f / 9 : 1.f / 36);
            float q = k + .5f * p * p;
            int plus = int(a.f[j] + rate * (w * (q + p) - a.f[j]) + .5f);
            int minus = int(a.f[j + 4] + rate * (w * (q - p) - a.f[j + 4]) + .5f);
            a.f[j] = int16_t(minus);
            a.f[j + 4] = int16_t(plus);
            total += plus + minus;
        }
        a.f[0] = int16_t(int(r) - total);
    }
    void geometry() {
        float s = sinf(angle * .0174533f), c = cosf(angle * .0174533f);
        for (int y = 0; y < ny; y++)
            for (int x = 0; x < nx; x++) {
                float a = x - 24.f, b = y - 25.5f, u = a * c - b * s, v = a * s + b * c;
                float t = clip((u + 14) / 28);
                float foil = 28 * .9f *
                             (.2969f * sqrtf(t) - .126f * t - .3516f * t * t + .2843f * t * t * t -
                              .1015f * t * t * t * t);
                bool block = body == 0 ? (a * a + b * b <= 24)
                             : body == 1
                                 ? (u >= -14 && u <= 14 && fabsf(v + 4 * t * (1 - t)) <= foil + .28f)
                                 : (body == 2 ? (fabsf(u) < 12 && v < 4 && v > -(fabsf(u + 2) < 6 ? 5 : 1))
                                              : fabsf(u) < 1.6f && fabsf(v) < 8);
                int i = y * nx + x;
                if (wall[i] && !block)
                    equilibrium(grid[i], Q, 0, 0, 1);
                wall[i] = block;
            }
    }
    void reset() {
        geometry();
        tick = 0;
        for (int i = 0; i < N; i++) {
            equilibrium(grid[i], Q, -.095f, 0, 1);
            vx[i] = 0;
            vy[i] = 0;
            rho[i] = Q;
        }
        for (auto &p : tracers) {
            p.x = rng.unit() * nx;
            p.y = rng.unit() * ny;
            p.px = p.x;
            p.py = p.y;
        }
    }
    bool begin() {
        if (!grid.alloc() || !vx.alloc() || !vy.alloc() || !rho.alloc() || !wall.alloc() || !pixels.alloc())
            return false;
        reset();
        return true;
    }
    void action() {
        body = (body + 1) % 4;
        reset();
    }
    void mode() { field = (field + 1) % 3; }
    void advance() {
        ++tick;
        for (int i = 0; i < N; i++) {
            if (wall[i]) {
                vx[i] = vy[i] = 0;
                rho[i] = Q;
                continue;
            }
            Cell &a = grid[i];
            auto f = a.f;
            int r = 0;
            for (int j = 0; j < 9; j++)
                r += f[j];
            if (r < 11000 || r > 22000) {
                stable = false;
                r = Q;
                equilibrium(a, Q, 0, 0, 1);
            }
            float inv = 1.f / r;
            float u = (f[1] + f[3] + f[8] - f[5] - f[7] - f[4]) * inv;
            float v = (f[2] + f[3] + f[4] - f[6] - f[7] - f[8]) * inv;
            if (tick < 85 && i % nx == 30 && i / nx == 24)
                v += .015f;
            vx[i] = int16_t(u * 10000);
            vy[i] = int16_t(v * 10000);
            rho[i] = int16_t(r);
            equilibrium(a, float(r), u, v, 1.89f);
        }
        for (int y = 0; y < ny; y++)
            for (int x = 0; x < nx; x++) {
                int i = y * nx + x;
                if (wall[i])
                    continue;
                for (int j = 1; j <= 4; j++) {
                    if (unsigned(x + dx[j]) >= nx)
                        continue;
                    int other = i + dx[j] + dy[j] * (y == ny - 1 ? nx - N : nx);
                    if (!wall[other])
                        std::swap(grid[i].f[j + 4], grid[other].f[j]);
                }
            }
        for (int y = 0; y < ny; y++) {
            int i = y * nx;
            equilibrium(grid[i], Q, -.095f, 0, 1);
            grid[i + nx - 1] = grid[i + nx - 2];
        }
    }
    void step(int ms) {
        int tilt = int(lean * 27);
        if (angle != tilt) {
            angle += limit(tilt - angle, -2, 2);
            geometry();
        }
        int count = limit(ms / 3, 1, 10);
        for (int k = 0; k < count; k++)
            advance();
        for (auto &p : tracers) {
            int i = limit(int(p.y), 0, ny - 1) * nx + limit(int(p.x), 0, nx - 1);
            p.px = p.x;
            p.py = p.y;
            p.x += vx[i] * .0001f * count;
            p.y += vy[i] * .0001f * count;
            if (p.x < 0 || p.y < 0 || p.x >= nx || p.y >= ny || wall[i] || rng.next() % 850 == 0) {
                p.px = p.x = rng.unit() * 3;
                p.py = p.y = rng.unit() * ny;
            }
        }
        for (int i = 0; i < N; i++) {
            if (wall[i]) {
                pixels[i] = rgb(242, 248, 255);
                continue;
            }
            int a =
                field == 1 ? int(sqrtf(float(vx[i] * vx[i] + vy[i] * vy[i])) * .45f) - 390 : (rho[i] - Q) * 2;
            if (field == 0) {
                int x = i % nx;
                int up = i < nx ? i + N - nx : i - nx, down = i + nx >= N ? i + nx - N : i + nx;
                int curl = (x == 0 || x == nx - 1) ? 0 : vy[i + 1] - vy[i - 1] - vx[down] + vx[up];
                a = curl * 3 / 4;
                if (abs(a) < 11)
                    a = 0;
            }
            int m = abs(a);
            Color mid = a > 0 ? rgb(255, 60, 31) : rgb(0, 170, 255);
            pixels[i] = m < 220 ? mix(rgb(9, 17, 45), mid, m)
                                : mix(mid, a > 0 ? rgb(255, 229, 64) : rgb(30, 255, 248), m - 220);
        }
    }
    void draw(Canvas c) const {
        c.box(0, 0, W, H, rgb(5, 12, 24));
        for (int y = 0; y < 120; y++) {
            int b = y * 51 * 256 / 120;
            for (int x = c.lo; x < c.hi; x++) {
                int a = x * 99 * 256 / W, i = (b >> 8) * nx + (a >> 8);
                Color p = mix(mix(pixels[i], pixels[i + 1], a & 255),
                              mix(pixels[i + nx], pixels[i + nx + 1], a & 255), b & 255);
                c.dot(x, y + 14, p);
            }
        }
        for (auto p : tracers)
            c.line(int(p.px * 2.4f), 14 + int(p.py * 2.33f), int(p.x * 2.4f), 14 + int(p.y * 2.33f),
                   rgb(113, 174, 202));
        c.text(5, 5, body == 0 ? "CYLINDER" : body == 1 ? "AIRFOIL" : body == 2 ? "CAR" : "PLATE", 65535);
        c.text(94, 5, "D2Q9", rgb(103, 173, 198));
        c.text(151, 5, field == 0 ? "VORTICITY" : field == 1 ? "SPEED" : "PRESSURE", 65535);
        for (int i = 0; i < 42; i++)
            c.box(193 + i, 5, 1, 5, mix(rgb(0, 199, 255), rgb(255, 72, 21), i * 6));
    }
    bool valid() const { return stable; }
};
} // namespace demo
