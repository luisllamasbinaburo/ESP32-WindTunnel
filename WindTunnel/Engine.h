// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <memory>
#include <new>
#ifdef min
#undef min
#undef max
#endif
namespace demo {
using std::max;
using std::min;
constexpr int W = 240, H = 135;
constexpr float tau = 6.283185307f;
inline int limit(int x, int a, int b) { return min(b, max(a, x)); }
inline float clip(float x, float a = 0, float b = 1) { return min(b, max(a, x)); }
inline uint32_t hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
struct Rng {
    uint32_t s = 124301;
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float unit() { return float(next() >> 8) * (1.f / 16777216.f); }
};
using Color = uint16_t;
inline Color rgb(int r, int g, int b) {
    return Color((limit(r, 0, 255) >> 3) << 11 | (limit(g, 0, 255) >> 2) << 5 | (limit(b, 0, 255) >> 3));
}
inline Color mix(Color a, Color b, int weight) {
    unsigned t = limit(weight, 0, 256), s = 256 - t;
    return Color((((a & 0xf800) * s + (b & 0xf800) * t) >> 8 & 0xf800) | (((a & 31) * s + (b & 31) * t) >> 8 & 31) |
                 (((a & 2016) * s + (b & 2016) * t) >> 8 & 2016));
}
struct Vec {
    float x = 0, y = 0, z = 0;
    Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec operator*(float k) const { return {x * k, y * k, z * k}; }
    Vec operator*(Vec b) const { return {x * b.x, y * b.y, z * b.z}; }
    float dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
    Vec cross(Vec b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    float length() const { return sqrtf(dot(*this)); }
    Vec norm() const { return *this * (1.f / max(.00001f, length())); }
};
// Storage lives off the small Arduino loop stack.
template <class T, int Count> struct Buffer {
    std::unique_ptr<T[]> p;
    bool alloc() {
        p.reset(new (std::nothrow) T[Count]{});
        return bool(p);
    }
    T &operator[](int i) { return p[i]; }
    const T &operator[](int i) const { return p[i]; }
};
struct Controls {
    float lean = 0, pitch = 0;
    void tilt(float x, float y) {
        lean = clip(x, -1, 1);
        pitch = clip(y, -1, 1);
    }
};
// Each worker may write only its own half-open interval of columns.
struct Canvas {
    Color *image;
    int lo, hi;
    void dot(int x, int y, Color color) {
        if (x >= lo && x < hi && unsigned(y) < H)
            image[y * W + x] = color;
    }
    void box(int x, int y, int w, int h, Color color) {
        int a = max(lo, x), b = min(hi, x + w);
        if (a >= b)
            return;
        for (int j = max(0, y); j < min(H, y + h); j++)
            std::fill(image + j * W + a, image + j * W + b, color);
    }
    void line(int x, int y, int u, int v, Color color) {
        int dx = abs(u - x), dy = -abs(v - y), sx = x < u ? 1 : -1, sy = y < v ? 1 : -1, e = dx + dy;
        for (;;) {
            dot(x, y, color);
            if (x == u && y == v)
                break;
            int e2 = e * 2;
            if (e2 >= dy) {
                e += dy;
                x += sx;
            }
            if (e2 <= dx) {
                e += dx;
                y += sy;
            }
        }
    }
    void disk(int x, int y, int r, Color color) {
        for (int j = -r; j <= r; j++) {
            int w = int(sqrtf(float(r * r - j * j)));
            box(x - w, y + j, 2 * w + 1, 1, color);
        }
    }
    void tri(int ax, int ay, int bx, int by, int cx, int cy, Color col) {
        if (ay > by) {
            std::swap(ax, bx);
            std::swap(ay, by);
        }
        if (ay > cy) {
            std::swap(ax, cx);
            std::swap(ay, cy);
        }
        if (by > cy) {
            std::swap(bx, cx);
            std::swap(by, cy);
        }
        if (ay == cy)
            return;
        for (int j = max(ay, 0); j <= min(H - 1, cy); j++) {
            int a = ax + (cx - ax) * (j - ay) / (cy - ay);
            int b =
                j < by ? ax + (bx - ax) * (j - ay) / (by - ay) : bx + (cx - bx) * (j - by) / max(1, cy - by);
            box(min(a, b), j, abs(a - b) + 1, 1, col);
        }
    }
    void text(int x, int y, const char *s, Color ink, int scale = 1) {
        // Each 15-bit glyph packs five rows, most significant row first.
        static const int glyph[] = {0x7b6f, 0x2492, 0x73e7, 0x73cf, 0x5bc9, 0x79cf, 0x79ef, 0x7249, 0x7bef,
                                    0x7bcf, 0x2bed, 0x6bae, 0x7927, 0x6b6e, 0x79e7, 0x79e4, 0x796f, 0x5bed,
                                    0x7497, 0x124e, 0x5bad, 0x4927, 0x5fed, 0x5f6d, 0x7b6f, 0x7be4, 0x7b7b,
                                    0x6bad, 0x79cf, 0x7492, 0x5b6f, 0x5b6a, 0x5bfd, 0x5aad, 0x5a92, 0x72a7};
        while (*s) {
            char k = *s++;
            int bits = k >= 'A' && k <= 'Z'   ? glyph[10 + k - 'A']
                       : k >= '0' && k <= '9' ? glyph[k - '0']
                       : k == '-'             ? 448
                       : k == '.'             ? 2
                       : k == '/'             ? 0x12a4
                       : k == ':'             ? 1040
                                              : 0;
            for (int i = 0; i < 15; i++)
                if (bits & (16384 >> i))
                    box(x + i % 3 * scale, y + i / 3 * scale, scale, scale, ink);
            x += 4 * scale;
        }
    }
    void tag(int x, int y, const char *s, Color ink = 65535) {
        int n = 0;
        while (s[n])
            n++;
        box(x, y, n * 4 + 7, 11, rgb(5, 11, 25));
        box(x, y, 1, 11, ink);
        text(x + 4, y + 3, s, ink);
    }
};
} // namespace demo
