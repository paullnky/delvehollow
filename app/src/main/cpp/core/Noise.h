#pragma once
#include <cmath>
#include <cstdint>

inline uint32_t hash2(int x, int y, uint32_t seed) {
    uint32_t h = seed ^ (uint32_t(x) * 0x27d4eb2du);
    h = (h << 13) | (h >> 19);
    h *= 0x165667b1u;
    h ^= uint32_t(y) * 0x9e3779b1u;
    h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13;
    return h;
}

inline float rnd01(int x, int y, uint32_t seed) {
    return (hash2(x, y, seed) & 0xFFFFFF) / float(0xFFFFFF);
}

inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

inline float valueNoise(float x, float y, uint32_t seed) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float tx = x - xi, ty = y - yi;
    tx = tx * tx * (3 - 2 * tx);
    ty = ty * ty * (3 - 2 * ty);
    float a = rnd01(xi, yi, seed),     b = rnd01(xi + 1, yi, seed);
    float c = rnd01(xi, yi + 1, seed), d = rnd01(xi + 1, yi + 1, seed);
    return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), ty);
}

// Mehrere Oktaven übereinander -> natürlicheres Gelände, Ergebnis 0..1
inline float fbm(float x, float y, uint32_t seed, int octaves = 4) {
    float sum = 0, amp = 0.5f, freq = 1, norm = 0;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * valueNoise(x * freq, y * freq, seed + i * 101);
        norm += amp; amp *= 0.5f; freq *= 2;
    }
    return sum / norm;
}

// ---- 3D-Variante (Höhlen, Erze) ----
inline uint32_t hash3(int x, int y, int z, uint32_t seed) {
    return hash2(x, y + int((uint32_t(z) * 0x9e3779b1u) >> 16), seed ^ (uint32_t(z) * 0x85ebca6bu));
}
inline float rnd01_3(int x, int y, int z, uint32_t seed) {
    return (hash3(x, y, z, seed) & 0xFFFFFF) / float(0xFFFFFF);
}
inline float noise3(float x, float y, float z, uint32_t seed) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y), zi = (int)std::floor(z);
    float tx = x - xi, ty = y - yi, tz = z - zi;
    tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty); tz = tz * tz * (3 - 2 * tz);
    auto r = [&](int dx, int dy, int dz) { return rnd01_3(xi + dx, yi + dy, zi + dz, seed); };
    float c00 = lerpf(r(0,0,0), r(1,0,0), tx), c10 = lerpf(r(0,1,0), r(1,1,0), tx);
    float c01 = lerpf(r(0,0,1), r(1,0,1), tx), c11 = lerpf(r(0,1,1), r(1,1,1), tx);
    return lerpf(lerpf(c00, c10, ty), lerpf(c01, c11, ty), tz);
}

// Gut durchmischter Teil-Seed (Murmur-Finalizer), damit Felder mit benachbarten
// Salts nicht miteinander korrelieren (sonst entstehen viel zu große Höhlen).
inline uint32_t mixSeed(uint32_t s, uint32_t salt) {
    uint32_t h = s * 0x9E3779B1u + salt * 0x85EBCA6Bu;
    h ^= h >> 16; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
    return h;
}

inline float smoothstepf(float v, float a, float b) {
    float t = (v - a) / (b - a);
    t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
    return t * t * (3.f - 2.f * t);
}
