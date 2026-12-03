#pragma once
// ab 1.82: Schwefelblock (nach der Vorlage), einheitliches Ziegelbild für Stein-, Schnee-, Basalt-, Salz- und Schwefelziegel
// (dasselbe Muster wie bei den übrigen Gesteinsziegeln: vier Reihen, versetzt, Lichtkante oben, dunklere Unterkante, tiefe Fuge),
// Salz (ersetzt den weißen Marmor), Schwefelfackel
#include "Textures181.h"

namespace tex182 {
static const uint8_t SULFUR[256 * 3] = {71, 120, 46, 59, 105, 41, 59, 105, 41, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 100, 151, 60, 117, 167, 69, 71, 120, 46, 59, 105, 41, 59, 105, 41, 71, 120, 46, 85, 135, 53, 85, 135, 53, 59, 105, 41, 59, 105, 41, 85, 135, 53, 59, 105, 41, 59, 105, 41, 85, 135, 53, 71, 120, 46, 85, 135, 53, 100, 151, 60, 100, 151, 60, 85, 135, 53, 59, 105, 41, 71, 120, 46, 71, 120, 46, 85, 135, 53, 100, 151, 60, 71, 120, 46, 85, 135, 53, 85, 135, 53, 59, 105, 41, 59, 105, 41, 59, 105, 41, 50, 90, 35, 71, 120, 46, 71, 120, 46, 117, 167, 69, 85, 135, 53, 59, 105, 41, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 59, 105, 41, 50, 90, 35, 50, 90, 35, 50, 90, 35, 59, 105, 41, 85, 135, 53, 100, 151, 60, 85, 135, 53, 59, 105, 41, 71, 120, 46, 100, 151, 60, 71, 120, 46, 59, 105, 41, 59, 105, 41, 85, 135, 53, 71, 120, 46, 50, 90, 35, 50, 90, 35, 71, 120, 46, 71, 120, 46, 71, 120, 46, 59, 105, 41, 59, 105, 41, 59, 105, 41, 100, 151, 60, 117, 167, 69, 100, 151, 60, 85, 135, 53, 59, 105, 41, 59, 105, 41, 71, 120, 46, 59, 105, 41, 59, 105, 41, 59, 105, 41, 59, 105, 41, 59, 105, 41, 59, 105, 41, 71, 120, 46, 59, 105, 41, 71, 120, 46, 100, 151, 60, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 59, 105, 41, 71, 120, 46, 85, 135, 53, 59, 105, 41, 59, 105, 41, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 85, 135, 53, 100, 151, 60, 85, 135, 53, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 59, 105, 41, 85, 135, 53, 100, 151, 60, 117, 167, 69, 100, 151, 60, 100, 151, 60, 100, 151, 60, 117, 167, 69, 117, 167, 69, 85, 135, 53, 85, 135, 53, 85, 135, 53, 71, 120, 46, 59, 105, 41, 50, 90, 35, 59, 105, 41, 71, 120, 46, 71, 120, 46, 100, 151, 60, 117, 167, 69, 100, 151, 60, 100, 151, 60, 85, 135, 53, 117, 167, 69, 117, 167, 69, 71, 120, 46, 71, 120, 46, 71, 120, 46, 59, 105, 41, 85, 135, 53, 59, 105, 41, 71, 120, 46, 100, 151, 60, 100, 151, 60, 100, 151, 60, 71, 120, 46, 85, 135, 53, 85, 135, 53, 100, 151, 60, 117, 167, 69, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 85, 135, 53, 85, 135, 53, 100, 151, 60, 85, 135, 53, 85, 135, 53, 85, 135, 53, 71, 120, 46, 100, 151, 60, 100, 151, 60, 85, 135, 53, 71, 120, 46, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 100, 151, 60, 100, 151, 60, 100, 151, 60, 100, 151, 60, 71, 120, 46, 50, 90, 35, 59, 105, 41, 100, 151, 60, 100, 151, 60, 59, 105, 41, 85, 135, 53, 71, 120, 46, 59, 105, 41, 71, 120, 46, 71, 120, 46, 100, 151, 60, 85, 135, 53, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 59, 105, 41, 71, 120, 46, 100, 151, 60, 85, 135, 53, 85, 135, 53, 59, 105, 41, 59, 105, 41, 50, 90, 35, 71, 120, 46, 85, 135, 53, 85, 135, 53, 85, 135, 53, 59, 105, 41, 71, 120, 46, 71, 120, 46, 59, 105, 41, 71, 120, 46, 85, 135, 53, 85, 135, 53, 71, 120, 46, 59, 105, 41, 85, 135, 53, 71, 120, 46, 50, 90, 35, 59, 105, 41, 71, 120, 46, 59, 105, 41, 50, 90, 35, 71, 120, 46, 85, 135, 53, 71, 120, 46, 85, 135, 53, 71, 120, 46, 71, 120, 46, 71, 120, 46, 71, 120, 46, 59, 105, 41, 100, 151, 60, 100, 151, 60, 59, 105, 41, 71, 120, 46};
}  // namespace tex182

inline void makeAtlas182(std::vector<uint8_t>& px) {
    using namespace tex181;
    // Ziegelbild aus der Vorlage der Gesteinsziegel: Helligkeit je Pixel relativ zum mittleren Ziegel
    float K[256];
    {
        const uint8_t* t = itemtex::MARBLE_BRICKS_TEX;
        float sum = 0.f; int n = 0;
        for (int i = 0; i < 256; ++i) { const float l = 0.30f * t[i * 3] + 0.59f * t[i * 3 + 1] + 0.11f * t[i * 3 + 2]; if (l > 120.f) { sum += l; ++n; } }
        const float mean = sum / float(std::max(1, n));
        for (int i = 0; i < 256; ++i) K[i] = (0.30f * t[i * 3] + 0.59f * t[i * 3 + 1] + 0.11f * t[i * 3 + 2]) / mean;
    }
    auto copyTile = [&](int src, std::vector<uint8_t>& out) { out.resize(256 * 3); for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = at(px, src, x, y); for (int c = 0; c < 3; ++c) out[size_t((y * 16 + x) * 3 + c)] = q[c]; } };
    // Ziegel aus einem Grundbild: Gestein leicht geglättet, mal Ziegelbild; dunkle Gesteine bekommen etwas mehr Kontrast
    auto brickify = [&](const uint8_t* base, int dst) {
        float mean[3] = {0, 0, 0};
        for (int i = 0; i < 256; ++i) for (int c = 0; c < 3; ++c) mean[c] += base[i * 3 + c] / 256.f;
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const int i = y * 16 + x;
                float col[3];
                for (int c = 0; c < 3; ++c) {
                    const float b = 0.6f * base[i * 3 + c] + 0.4f * mean[c];
                    col[c] = b * K[i] + (K[i] - 1.f) * 40.f;
                }
                put(px, dst, x, y, col[0], col[1], col[2]);
            }
    };
    std::vector<uint8_t> b;
    // Salz: das frühere Bleichsalz (Vorlage) auf dem Platz des weißen Marmors
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &SALT[(y * 16 + x) * 3]; put(px, TILE_MARBLE, x, y, q[0], q[1], q[2]); put(px, TILE_BLEACH_SALT, x, y, q[0], q[1], q[2]); }
    brickify(SALT, TILE_MARBLE_BRICKS);
    copyTile(TILE_STONE, b); brickify(b.data(), TILE_STONE_BRICKS);
    copyTile(TILE_SNOW, b); brickify(b.data(), TILE_SNOW_BRICKS);
    b.resize(256 * 3); for (int i = 0; i < 256; ++i) { b[size_t(i * 3)] = BASALT[i]; b[size_t(i * 3 + 1)] = BASALT[i]; b[size_t(i * 3 + 2)] = uint8_t(BASALT[i] + 1); }
    brickify(b.data(), TILE_BASALT_BRICKS);
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = &tex182::SULFUR[(y * 16 + x) * 3]; put(px, TILE_SULFUR_BLOCK, x, y, q[0], q[1], q[2]); }
    brickify(tex182::SULFUR, TILE_SULFUR_BRICKS);
    // Schwefelfackel: Stab wie die Fackel, Flamme hellgrün
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint8_t* q = at(px, TILE_TORCH, x, y);
            put(px, TILE_SULFUR_TORCH, x, y, q[0], q[1], q[2], q[3]);
            if ((x == 7 || x == 8) && y == 7) put(px, TILE_SULFUR_TORCH, x, y, 120, 220, 40);
            if ((x == 7 || x == 8) && y == 6) put(px, TILE_SULFUR_TORCH, x, y, 215, 255, 140);
        }
}
