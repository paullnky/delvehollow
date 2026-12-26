#pragma once
#include <array>
// Prozedural erzeugter Textur-Atlas: feines Pixelrauschen in wenigen Farbtönen (Pixel-Art mit eigenen Farben
// und Mustern). Alles ist pixelweise oder periodisch erzeugt,
// daher kacheln die Texturen ohne Nähte.
#include "Noise.h"
#include "RefTextures.h"
#include "Textures234.h"
#include "Textures236.h"
#include "MobTextures.h"
#include "ItemTextures.h"
#include "ItemTextures2.h"
#include "PlayerTextures.h"
#include "ItemTextures3.h"
#include "ItemTextures4.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// ab 1.49 32 x 32 Kacheln (vorher 16 x 16, das war voll)
constexpr int ATLAS_N = 64, TILE_PX = 16, ATLAS_PX = ATLAS_N * TILE_PX;  // ab 1.76 64 x 64 Kacheln (vorher 32 x 32, war voll)
constexpr int ATLAS_MAX_MIP = TILE_PX >= 32 ? 5 : 4;  // log2(TILE_PX): Mip-Texel überspannen nie zwei Kacheln -> kein Übersprechen
enum Tile { TILE_GRASS_TOP = 0, TILE_GRASS_SIDE, TILE_DIRT, TILE_STONE, TILE_SAND,
            TILE_WOOD_SIDE, TILE_WOOD_TOP, TILE_LEAVES, TILE_WATER,
            TILE_COAL, TILE_IRON, TILE_GOLD, TILE_DIAMOND, TILE_FIRE_OPAL_ORE, TILE_GLASIT, TILE_FROSTIUM, TILE_SNOW,
            TILE_PLANKS, TILE_COBBLE, TILE_CRAFT_TOP, TILE_CRAFT_SIDE, TILE_FURNACE_SIDE, TILE_FURNACE_TOP,
            TILE_SANDSTONE_TOP, TILE_SANDSTONE_SIDE, TILE_PALM_SIDE, TILE_PALM_TOP /* ab 1.48 Palme (vorher Kaktus) */, TILE_GLASS,
            TILE_CHEST_SIDE, TILE_CHEST_TOP, TILE_TORCH, TILE_GRAVEL, TILE_BEDROCK, TILE_SAPLING, TILE_LAVA, TILE_LADDER, TILE_ASH, TILE_BURNT_BUSH,
            TILE_ANVIL_TOP, TILE_ANVIL_SIDE, TILE_ANVIL_ICON /* Amboss-Symbol fürs Inventar */, TILE_JUMP /* Sprung-Knopf (UI) */,
            TILE_RESPAWN, TILE_RESPAWN_ICON, TILE_DOOR_LOWER, TILE_DOOR_UPPER, TILE_GRAVE, TILE_FURNACE_LIT,
            // Tiere: Felle aus der Vorlage (Reihenfolge wie mobtex::), dazu ein paar einfache Flächen
            TILE_SC_TOP, TILE_SC_SIDE, TILE_SC_BELLY, TILE_SC_HEAD, TILE_SC_LEG, TILE_SC_CLAW, TILE_SC_TAIL, TILE_SC_STING,
            TILE_PG_BACK, TILE_PG_BELLY, TILE_PG_FACE, TILE_PG_WING, TILE_PG_FEET,
            TILE_BR_HTOP, TILE_BR_HBOT, TILE_BR_HLEFT, TILE_BR_HRIGHT, TILE_BR_HFRONT, TILE_BR_HBACK,
            TILE_BR_TOP, TILE_BR_BOT, TILE_BR_SIDE, TILE_BR_SIDE2, TILE_BR_FRONT, TILE_BR_BACK, TILE_BR_LEG, TILE_BR_SNOUT, TILE_BR_PINK, TILE_BR_TUSK,
            TILE_CR_TOP, TILE_CR_SIDE, TILE_CR_BELLY, TILE_CR_FACE, TILE_CR_LEG, TILE_CR_TAIL,
            TILE_GS_HEAD_F, TILE_GS_HEAD_B, TILE_GS_HEAD_S, TILE_GS_HEAD_T, TILE_GS_BODY_F, TILE_GS_BODY_B, TILE_GS_ARM_F, TILE_GS_ARM_S, TILE_GS_LEG_F,  // Gruftschreiter (ab 1.44, statt Ratte)
            TILE_FX_FACE, TILE_FX_EAR, TILE_FX_HSIDE, TILE_FX_SIDE, TILE_FX_TOP, TILE_FX_CHEST, TILE_FX_LEG, TILE_FX_TAIL, TILE_FX_TIP,
            TILE_CB_TOP, TILE_CB_FRONT, TILE_CB_EYE, TILE_CB_CLAW, TILE_CB_ARM, TILE_CB_LEG, TILE_CB_SIDE, TILE_CB_UNDER,
            TILE_GS_LEG_S, TILE_GS_ARM_B, TILE_GS_LEG_B,
            TILE_LX_FACE, TILE_LX_EAR, TILE_LX_HSIDE, TILE_LX_SIDE, TILE_LX_TOP, TILE_LX_CHEST, TILE_LX_LEG, TILE_LX_TAIL, TILE_LX_TIP,  // Azurluchs (ab 1.52)
            TILE_MOB_ORANGE, TILE_MOB_DARK, TILE_ANTLER,
            // Rubinwald (ab 1.33): aus den normalen Kacheln umgefärbt (siehe unten), Wolken: weiß
            TILE_RUBY_GRASS_TOP, TILE_RUBY_GRASS_SIDE, TILE_RUBY_LOG_SIDE, TILE_RUBY_LOG_TOP, TILE_RUBY_LEAVES, TILE_RUBY_PLANKS,
            TILE_RUBY_ORE, TILE_RUBY_SAPLING, TILE_CLOUD,
            TILE_COTTON_LOWER, TILE_COTTON_UPPER, TILE_COTTON_SPROUT,  // Baumwolle (ab 1.35)
            // ab 1.38: Werkbank mit eigener Vorder-, Rück-, Links-, Rechts- und Unterseite (TILE_CRAFT_SIDE = vorne), Recycler
            TILE_CRAFT_BACK, TILE_CRAFT_LEFT, TILE_CRAFT_RIGHT, TILE_CRAFT_BOTTOM,
            TILE_RC_FRONT, TILE_RC_BACK, TILE_RC_LEFT, TILE_RC_RIGHT, TILE_RC_TOP, TILE_RC_BOTTOM,
            // ab 1.39: Holztür nach der Vorlage (TILE_DOOR_LOWER/UPPER = Vorderseite mit Griff)
            TILE_DOOR_BACK_L, TILE_DOOR_BACK_U, TILE_DOOR_LATCH_L, TILE_DOOR_LATCH_U, TILE_DOOR_HINGE_L, TILE_DOOR_HINGE_U,
            TILE_DOOR_TOP, TILE_DOOR_BOTTOM,
            // ab 1.41: Truhe mit allen Seiten (TILE_CHEST_SIDE = vorne mit Schloss, TILE_CHEST_TOP = oben)
            TILE_CHEST_BACK, TILE_CHEST_LEFT, TILE_CHEST_RIGHT, TILE_CHEST_BOTTOM,
            TILE_HOOK,  // Angelhaken auf dem Wasser (ab 1.45)
            TILE_SUN, TILE_MOON,  // Himmel (ab 1.46)
            TILE_PALM_LEAVES,     // Palmblätter (ab 1.48)
            TILE_PALM_PLANKS, TILE_PALM_SAPLING, TILE_SPRUCE_SIDE, TILE_SPRUCE_TOP, TILE_SPRUCE_LEAVES, TILE_SPRUCE_PLANKS, TILE_SPRUCE_SAPLING,  // ab 1.49
            TILE_SERPENTINITE, TILE_SERP_BRICKS, TILE_GNEISS, TILE_GNEISS_BRICKS,  // ab 1.50
            TILE_FLUORITE, TILE_FLUORITE_BRICKS, TILE_RHYOLITE, TILE_RHYOLITE_BRICKS, TILE_LIMONITE, TILE_LIMONITE_BRICKS, TILE_MARBLE, TILE_MARBLE_BRICKS, TILE_BLUESCHIST, TILE_BLUESCHIST_BRICKS,  // ab 1.51
            TILE_AZURE_LOG_SIDE, TILE_AZURE_LOG_TOP, TILE_AZURE_PLANKS, TILE_AZURE_LEAVES, TILE_AZURE_GRASS_SIDE, TILE_AZURE_GRASS_TOP, TILE_AZURE_SAPLING, TILE_AZURITE_ORE,  // ab 1.52 Azurwald
            TILE_GH_HF, TILE_GH_HL, TILE_GH_HB, TILE_GH_HR, TILE_GH_HT, TILE_GH_HD, TILE_GH_BF, TILE_GH_BL, TILE_GH_BB, TILE_GH_BR, TILE_GH_BT, TILE_GH_BD,  // ab 1.53 Geist
            TILE_PHANTOM_TORCH, TILE_PH_CHEST_FRONT, TILE_PH_CHEST_BACK, TILE_PH_CHEST_LEFT, TILE_PH_CHEST_RIGHT, TILE_PH_CHEST_TOP, TILE_PH_CHEST_BOTTOM,  // ab 1.54
            TILE_BURNT_SIDE,  // ab 1.58 verbrannte Erde (oben: TILE_ASH, unten: TILE_DIRT)
            // ab 1.59 Zaun, Zauntor, Glasscheibe (16 Rahmen-Varianten)
            TILE_FENCE, TILE_FENCE_TOP, TILE_FENCE_ICON, TILE_GATE, TILE_GATE_TOPX, TILE_GATE_TOPZ, TILE_GATE_END, TILE_GATE_ICON, TILE_PANE_EDGE, TILE_PANE_ICON,
            TILE_PANE0, TILE_PANE_LAST = TILE_PANE0 + 15,
            // ab 1.60 Goldholz (fliegende Inseln) und gelbes Gras
            TILE_GOLD_LOG_SIDE, TILE_GOLD_LOG_TOP, TILE_GOLD_LEAVES, TILE_GOLD_PLANKS, TILE_GOLD_SAPLING, TILE_YELLOW_GRASS_TOP, TILE_YELLOW_GRASS_SIDE,
            // ab 1.61 Goldadler und Heißluftballon
            TILE_EG_BODY, TILE_EG_CHEST, TILE_EG_HEADF, TILE_EG_HEADS, TILE_EG_HEADT, TILE_EG_WING, TILE_EG_TAIL, TILE_EG_BEAK, TILE_EG_FOOT, TILE_EG_BIB,
            TILE_BL_CLOTH, TILE_BL_CAP, TILE_BL_FLOOR, TILE_BL_SIDE, TILE_BL_ROPE, TILE_BL_POST, TILE_BL_CRATE, TILE_BL_LANTERN, TILE_BL_BAG,
            TILE_PL0, TILE_PL_LAST = TILE_PL0 + 35,  // ab 1.61 Spieler: 6 Teile x 6 Seiten (Player.h)
            // ab 1.62: Wildgras (4 Farben x 12 Formen), Qualle, Blut
            TILE_WG0, TILE_WG_LAST = TILE_WG0 + 47, TILE_JF_TOP, TILE_JF_SIDE, TILE_JF_BOTTOM, TILE_JF_TENT, TILE_BLOOD, TILE_JELLY /* ab 1.63 Geleeblock */,
            TILE_CRACK0 /* + 0..9: Risse beim Abbauen */, TILE_CRACKEND = TILE_CRACK0 + 9,
            TILE_ITEM0 /* + 0..60 (41-48 Frostium, 49-56 Schwerter, 57-60 Schattenrüstung): Item-Symbole (Stock, Kohle, Barren, Diamant, Werkzeuge, Feueropal, Feueropal-Werkzeuge, Rüstung, Glasit, Glasit-Werkzeuge) */ };

namespace atlas_detail {
struct Col { float r, g, b; };
inline Col scale(Col c, float k) { return {c.r * k, c.g * k, c.b * k}; }

// Kachelbares Value-Noise: u,v in [0,1), P Gitterzellen pro Kachel (Rand wird umgebrochen)
inline float tn(float u, float v, int P, uint32_t salt) {
    float x = u * P, y = v * P;
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float tx = x - xi, ty = y - yi;
    tx = tx * tx * (3 - 2 * tx);
    ty = ty * ty * (3 - 2 * ty);
    auto h = [&](int ix, int iy) { return rnd01(((ix % P) + P) % P, ((iy % P) + P) % P, salt); };
    return lerpf(lerpf(h(xi, yi), h(xi + 1, yi), tx), lerpf(h(xi, yi + 1), h(xi + 1, yi + 1), tx), ty);
}
// Wählt aus einer Palette (dunkel -> hell) per Wert 0..1
inline int pick(float n, int count) { return std::min(count - 1, std::max(0, int(n * count))); }
}  // namespace atlas_detail

inline void makeAtlasExtras169(std::vector<uint8_t>& px);
inline void makeAtlasCave175(std::vector<uint8_t>& px);
inline void makeAtlas176(std::vector<uint8_t>& px);
inline void makeAtlas178(std::vector<uint8_t>& px);
inline void makeAtlas179(std::vector<uint8_t>& px);
inline void makeAtlas180(std::vector<uint8_t>& px);
inline void makeAtlas181(std::vector<uint8_t>& px);
inline void makeAtlas182(std::vector<uint8_t>& px);
inline void makeAtlas189(std::vector<uint8_t>& px);
inline void makeAtlas190(std::vector<uint8_t>& px);
inline void makeAtlas193(std::vector<uint8_t>& px);
inline void makeAtlas194(std::vector<uint8_t>& px);
inline void makeAtlas195(std::vector<uint8_t>& px);
inline void makeAtlas206(std::vector<uint8_t>& px);
inline void makeAtlas181Mobs(std::vector<uint8_t>& px);
inline void makeAtlas(std::vector<uint8_t>& px) {
    using namespace atlas_detail;
    px.assign(size_t(ATLAS_PX) * ATLAS_PX * 4, 255);
    struct Extras { std::vector<uint8_t>& p; ~Extras() { makeAtlasExtras169(p); makeAtlasCave175(p); makeAtlas176(p); makeAtlas178(p); makeAtlas179(p); makeAtlas180(p); makeAtlas181(p); makeAtlas181Mobs(p); makeAtlas182(p); makeAtlas189(p); makeAtlas190(p); makeAtlas193(p); makeAtlas194(p); makeAtlas195(p); makeAtlas206(p); } } extrasAtEnd{px};  // ab 1.69: zuletzt (nutzt fertige Kacheln); ab 1.75 Höhlen

    // Paletten, jeweils dunkel -> hell
    static const Col STONE_P[5] = {{0.38f, 0.39f, 0.42f}, {0.46f, 0.47f, 0.50f}, {0.53f, 0.54f, 0.57f}, {0.60f, 0.61f, 0.64f}, {0.68f, 0.69f, 0.71f}};
    static const Col LEAF_P[4]  = {{0.09f, 0.27f, 0.07f}, {0.14f, 0.36f, 0.10f}, {0.20f, 0.46f, 0.14f}, {0.29f, 0.58f, 0.19f}};
    static const Col BEDROCK_P[5] = {{0.05f, 0.05f, 0.06f}, {0.12f, 0.12f, 0.13f}, {0.20f, 0.20f, 0.22f}, {0.29f, 0.29f, 0.31f}, {0.38f, 0.38f, 0.40f}};
    static const Col ORE_P[7][3] = {
        {{0.09f, 0.09f, 0.10f}, {0.17f, 0.17f, 0.18f}, {0.28f, 0.28f, 0.30f}},   // Kohle
        {{0.72f, 0.53f, 0.41f}, {0.83f, 0.64f, 0.51f}, {0.93f, 0.77f, 0.64f}},   // Eisen
        {{0.90f, 0.72f, 0.12f}, {0.98f, 0.84f, 0.22f}, {1.00f, 0.94f, 0.55f}},   // Gold
        {{0.16f, 0.68f, 0.72f}, {0.30f, 0.86f, 0.88f}, {0.72f, 0.98f, 0.98f}},   // Diamant
        {{0.62f, 0.10f, 0.04f}, {0.95f, 0.40f, 0.06f}, {1.00f, 0.80f, 0.30f}},   // ab 1.89 Feueropal: glutrot, orange, goldgelb (bis 1.88 Obsidianit, dunkelviolett)
        {{0.36f, 0.78f, 0.36f}, {0.52f, 0.92f, 0.48f}, {0.76f, 1.00f, 0.70f}},   // Glasit (hellgrün)
        {{0.80f, 0.85f, 0.90f}, {0.93f, 0.96f, 0.99f}, {1.00f, 1.00f, 1.00f}}};  // Frostium (weiß, leicht eisblau)

    // Pixel aus den Vorlage-Texturen (RefTextures.h); bei anderer Kachelgröße skaliert abgetastet
    auto ref = [&](int tex, int x, int y, float* alpha = nullptr) {
        const uint8_t* p = reftex::pixels(tex) + ((y * 16 / TILE_PX) * 16 + (x * 16 / TILE_PX)) * 4;
        if (alpha) *alpha = p[3] / 255.f;
        return Col{p[0] / 255.f, p[1] / 255.f, p[2] / 255.f};
    };
    auto t234 = [](const uint8_t* t, int x, int y) { const uint8_t* q = t + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3; return Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f}; };  // ab 2.34
    auto stoneCol = [&](int x, int y, float, float) { return t234(tex234::STONE, x, y); };  // Stein (und Grundlage der Erze) aus der Vorlage

    // Erze: 4-5 einzelne Klumpen (Radius 1,7-2,3 Pixel) mit Abstand zueinander, alle mindestens 2 Pixel vom Rand entfernt,
    // damit sich auf benachbarten Blöcken keine Flecken über die Kante ziehen. 0 = Stein, 1 = Rand (dunkel), 2 = Erz, 3 = Glanz.
    const int NPX = TILE_PX * TILE_PX;
    std::vector<uint8_t> oreMask(size_t(7) * NPX, 0);
    for (int k = 0; k < 7; ++k) {
        uint32_t so = 5000u + 100u * uint32_t(TILE_COAL + k) + 21u;
        float bx[6], by[6], br[6];
        int nb = 0;
        const int want = 4 + (rnd01(k, 0, so) < 0.5f ? 1 : 0);
        for (int tries = 0; tries < 400 && nb < want; ++tries) {
            const float r = 1.7f + 0.6f * rnd01(tries, 1, so + 1);
            const float lo = 2.f + r, hi = 14.f - r;  // ganze Scheibe innerhalb [2, 14)
            const float x = lo + (hi - lo) * rnd01(tries, 2, so + 2), y = lo + (hi - lo) * rnd01(tries, 3, so + 3);
            bool ok = true;
            for (int i = 0; i < nb; ++i)
                if (std::hypot(x - bx[i], y - by[i]) < r + br[i] + 0.9f) ok = false;  // Klumpen berühren sich nicht
            if (!ok) continue;
            bx[nb] = x; by[nb] = y; br[nb] = r; ++nb;
        }
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const float fx = (x + 0.5f) * 16.f / TILE_PX, fy = (y + 0.5f) * 16.f / TILE_PX;
                if (fx < 2.f || fx > 14.f || fy < 2.f || fy > 14.f) continue;
                for (int i = 0; i < nb; ++i) {
                    const float d = std::hypot(fx - bx[i], fy - by[i]) + 0.35f * (rnd01(x, y, so + 7) - 0.5f);  // leicht unregelmäßiger Rand
                    if (d >= br[i]) continue;
                    uint8_t v = d < br[i] * 0.45f ? 3 : (d > br[i] * 0.80f ? 1 : 2);
                    if (fx - bx[i] > 0.3f && fy - by[i] > 0.3f && v == 3) v = 2;  // Glanz nur links oben (Licht von links oben)
                    oreMask[size_t(k) * NPX + y * TILE_PX + x] = v;
                    break;
                }
            }
    }

    for (int tile = TILE_GRASS_TOP; tile <= TILE_AZURE_GRASS_TOP; ++tile)
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                float u = (x + 0.5f) / TILE_PX, v = (y + 0.5f) / TILE_PX;
                uint32_t S = 5000u + 100u * uint32_t(tile);
                float ph = rnd01(x, y, S + 5);  // Pixelrauschen
                Col c{1, 1, 1};
                float a = 1.f;
                if (tile >= TILE_SC_TOP && tile <= TILE_LX_TIP) {  // Tierfelle aus den Vorlagen (Reihenfolge wie mobtex::)
                    const uint8_t* d = mobtex::DATA[tile - TILE_SC_TOP] + (y * 16 + x) * 3;
                    c = Col{d[0] / 255.f, d[1] / 255.f, d[2] / 255.f};
                } else
                switch (tile) {
                    case TILE_GRASS_TOP: c = t234(tex234::GRASS_TOP, x, y); break;    // ab 2.34 neue Vorlagen (Textures234.h)
                    case TILE_GRASS_SIDE: c = t234(tex234::GRASS_SIDE, x, y); break;
                    case TILE_DIRT: c = t234(tex234::DIRT, x, y); break;
                    case TILE_STONE: c = stoneCol(x, y, u, v); break;
                    case TILE_SAND: c = t234(tex234::SAND, x, y); break;
                    case TILE_WOOD_SIDE:
                    case TILE_WOOD_TOP: {
                        if (tile == TILE_WOOD_SIDE) {
                            c = ref(reftex::LOG, x, y);  // Rinde aus der Vorlage
                        } else {  // Oberseite wie in der Vorlage: helle, konzentrische Ringe, Rinde als Rand
                            const auto& RP = reftex::ringPalette();
                            const Col base{RP[0][0], RP[0][1], RP[0][2]};
                            const Col ringC[3] = {scale(base, 1.16f), scale(base, 1.0f), scale(base, 0.80f)};
                            float cx = (TILE_PX - 1) * 0.5f, dx = x - cx, dy = y - cx;
                            float edge = std::max(std::fabs(dx), std::fabs(dy));
                            if (edge > TILE_PX * 0.5f - 1.5f) c = ref(reftex::LOG, x, (y * 7 + x) % TILE_PX);  // Rindenrand
                            else {
                                const int ring = int(edge * (16.f / TILE_PX));
                                c = scale(ringC[ring % 2 == 0 ? (ring % 4 == 0 ? 0 : 1) : 2], 0.96f + 0.08f * ph);  // Jahresringe
                            }
                        }
                        break;
                    }
                    case TILE_LEAVES: c = ref(reftex::LEAVES, x, y, &a); break;  // aus der Vorlage, Löcher durchsichtig
                    case TILE_WATER: {  // ab 1.45 aus der Vorlage (durchsichtig wie bisher: beim Zeichnen 80 % deckend)
                        const uint8_t* q = itemtex::WATER_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_HOOK: case TILE_SUN: case TILE_MOON: {  // Angelhaken, Sonne, Mond: Rest durchsichtig
                        const uint8_t* src = tile == TILE_HOOK ? itemtex::HOOK_TEX : (tile == TILE_SUN ? itemtex::SUN_TEX : itemtex::MOON_TEX);
                        const uint8_t* q = src + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        a = q[3] > 127 ? 1.f : 0.f;
                        break;
                    }
                    case TILE_SNOW: {  // ab 1.46 aus der Vorlage
                        const uint8_t* q = itemtex::SNOW_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_PLANKS:
                        c = ref(reftex::PLANKS, x, y);  // Bretter aus der Vorlage
                        break;
                    case TILE_CRAFT_SIDE: case TILE_CRAFT_BACK: case TILE_CRAFT_LEFT: case TILE_CRAFT_RIGHT: case TILE_CRAFT_TOP: case TILE_CRAFT_BOTTOM:
                    case TILE_RC_FRONT: case TILE_RC_BACK: case TILE_RC_LEFT: case TILE_RC_RIGHT: case TILE_RC_TOP: case TILE_RC_BOTTOM: {
                        // ab 1.38 aus der Vorlage: Werkbank und Recycler, jede Seite eigen (vorne, hinten, links, rechts, oben, unten)
                        const int wb[6] = {TILE_CRAFT_SIDE, TILE_CRAFT_BACK, TILE_CRAFT_LEFT, TILE_CRAFT_RIGHT, TILE_CRAFT_TOP, TILE_CRAFT_BOTTOM};
                        const uint8_t* q = nullptr;
                        for (int k = 0; k < 6; ++k) if (tile == wb[k]) q = itemtex::WB_FACES[k];
                        if (!q) q = itemtex::RC_FACES[tile - TILE_RC_FRONT];
                        q += ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_COBBLE: case TILE_FURNACE_SIDE: case TILE_FURNACE_LIT: {
                        c = ref(reftex::COBBLE, x, y);  // Bruchstein aus der Vorlage (auch Grundlage der Ofenseite)
                        if (tile == TILE_FURNACE_LIT) {  // brennender Ofen: helles Feuer in der Öffnung, glühender Rand
                            if (x >= 4 && x <= 11 && y >= 6 && y <= 12) {
                                const float fh = (12 - y) / 6.f + 0.35f * (rnd01(x, y, S + 21) - 0.5f);  // Flammen von unten nach oben
                                c = fh < 0.35f ? Col{1.f, 0.92f, 0.45f} : (fh < 0.7f ? Col{1.f, 0.62f, 0.12f} : (fh < 0.95f ? Col{0.80f, 0.28f, 0.05f} : Col{0.25f, 0.08f, 0.03f}));
                            }
                            if ((x == 3 || x == 12) && y >= 5 && y <= 13) c = Col{0.85f, 0.45f, 0.15f};
                            if (y == 5 && x >= 3 && x <= 12) c = Col{0.85f, 0.45f, 0.15f};
                        } else if (tile == TILE_FURNACE_SIDE) {  // Ofenöffnung
                            if (x >= 4 && x <= 11 && y >= 6 && y <= 12) c = Col{0.09f, 0.09f, 0.10f};
                            if (y == 12 && x >= 5 && x <= 10) c = Col{0.36f, 0.15f, 0.06f};  // Glut
                            if ((x == 3 || x == 12) && y >= 5 && y <= 13) c = STONE_P[4];
                            if ((y == 5) && x >= 3 && x <= 12) c = STONE_P[4];
                        }
                        break;
                    }
                    case TILE_FURNACE_TOP: {
                        c = scale(STONE_P[1 + pick(0.7f * ph + 0.3f * tn(u, v, 8, S), 3)], 1.0f);
                        if (x == 0 || x == 15 || y == 0 || y == 15) c = STONE_P[0];
                        if (x >= 5 && x <= 10 && y >= 5 && y <= 10) c = scale(STONE_P[0], 0.85f);  // Schornstein
                        break;
                    }
                    case TILE_SANDSTONE_TOP: case TILE_SANDSTONE_SIDE: {  // ab 1.39 aus der Sandtextur (der Vorlage), fester und geschichtet
                        const uint8_t* q = itemtex::SAND_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        const Col sand{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f}, mean{0.862f, 0.780f, 0.585f};
                        c = Col{0.55f * sand.r + 0.45f * mean.r, 0.55f * sand.g + 0.45f * mean.g, 0.55f * sand.b + 0.45f * mean.b};  // ruhiger als Sand
                        if (tile == TILE_SANDSTONE_TOP) {
                            c = scale(c, 0.97f);
                            if (x == 0 || y == 0 || x == 15 || y == 15) c = scale(c, 0.88f);  // Rand der Platte
                        } else {
                            const int yy = y * 16 / TILE_PX;
                            c = scale(c, 0.96f);
                            if (yy % 5 == 4) c = scale(c, 0.82f);       // Schichtfugen
                            else if (yy % 5 == 0) c = scale(c, 1.04f);
                        }
                        break;
                    }
                    case TILE_PALM_SIDE: case TILE_PALM_TOP: {  // ab 1.48 aus der Vorlage (Palmenstamm)
                        const uint8_t* q = (tile == TILE_PALM_TOP ? itemtex::PALM_TOP_TEX : itemtex::PALM_SIDE_TEX) + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_PALM_PLANKS: case TILE_SPRUCE_SIDE: case TILE_SPRUCE_PLANKS: {  // ab 1.49 aus den Vorlagen
                        const uint8_t* src = tile == TILE_PALM_PLANKS ? itemtex::PALM_PLANKS_TEX : (tile == TILE_SPRUCE_SIDE ? itemtex::SPRUCE_SIDE_TEX : itemtex::SPRUCE_PLANKS_TEX);
                        const uint8_t* q = src + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_SERPENTINITE: case TILE_SERP_BRICKS: case TILE_GNEISS: case TILE_GNEISS_BRICKS: {  // ab 1.50 nach der Vorlage
                        const uint8_t* src = tile == TILE_SERPENTINITE ? itemtex::SERPENTINITE_TEX : tile == TILE_SERP_BRICKS ? itemtex::SERP_BRICKS_TEX
                                           : tile == TILE_GNEISS ? itemtex::GNEISS_TEX : itemtex::GNEISS_BRICKS_TEX;
                        const uint8_t* q = src + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_FLUORITE: case TILE_FLUORITE_BRICKS: case TILE_RHYOLITE: case TILE_RHYOLITE_BRICKS: case TILE_LIMONITE: case TILE_LIMONITE_BRICKS: case TILE_MARBLE: case TILE_MARBLE_BRICKS: case TILE_BLUESCHIST: case TILE_BLUESCHIST_BRICKS: {  // ab 1.51
                        const uint8_t* src = nullptr;
                        switch (tile) {
                            case TILE_FLUORITE: src = itemtex::FLUORITE_TEX; break; case TILE_FLUORITE_BRICKS: src = itemtex::FLUORITE_BRICKS_TEX; break;
                            case TILE_RHYOLITE: src = itemtex::RHYOLITE_TEX; break; case TILE_RHYOLITE_BRICKS: src = itemtex::RHYOLITE_BRICKS_TEX; break;
                            case TILE_LIMONITE: src = itemtex::LIMONITE_TEX; break; case TILE_LIMONITE_BRICKS: src = itemtex::LIMONITE_BRICKS_TEX; break;
                            case TILE_MARBLE: src = itemtex::MARBLE_TEX; break; case TILE_MARBLE_BRICKS: src = itemtex::MARBLE_BRICKS_TEX; break;
                            case TILE_BLUESCHIST: src = itemtex::BLUESCHIST_TEX; break; case TILE_BLUESCHIST_BRICKS: src = itemtex::BLUESCHIST_BRICKS_TEX; break;
                            default: break;
                        }
                        const uint8_t* q = src + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_AZURE_LOG_SIDE: case TILE_AZURE_LOG_TOP: case TILE_AZURE_PLANKS: case TILE_AZURE_LEAVES: case TILE_AZURE_GRASS_SIDE: case TILE_AZURE_GRASS_TOP: {  // ab 1.52 nach der Vorlage
                        const uint8_t* src = tile == TILE_AZURE_LOG_SIDE ? itemtex::AZURE_LOG_SIDE_TEX : tile == TILE_AZURE_LOG_TOP ? itemtex::AZURE_LOG_TOP_TEX
                                           : tile == TILE_AZURE_PLANKS ? itemtex::AZURE_PLANKS_TEX : tile == TILE_AZURE_LEAVES ? itemtex::AZURE_LEAVES_TEX
                                           : tile == TILE_AZURE_GRASS_SIDE ? itemtex::AZURE_GRASS_SIDE_TEX : itemtex::AZURE_GRASS_TOP_TEX;
                        const uint8_t* q = src + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        if (q[3] < 128) { c = Col{0.33f, 0.52f, 0.64f}; a = 0.f; }  // Laublöcher: durchsichtig, Farbe fürs Mipmapping
                        if (tile == TILE_AZURE_LEAVES) {  // ab 1.96 kräftigeres Blau (Sättigung 1,7-fach, etwas heller): wirkte grau
                            const float l = 0.30f * c.r + 0.59f * c.g + 0.11f * c.b;
                            auto sat = [&](float v) { return std::max(0.f, std::min(1.f, (l + (v - l) * 1.7f) * 1.06f)); };
                            c = Col{sat(c.r), sat(c.g), sat(c.b)};
                        }
                        break;
                    }
                    case TILE_PALM_SAPLING: case TILE_SPRUCE_SAPLING: {  // ab 1.49: Setzlinge als kleine Pixelbilder
                        const uint8_t* q = (tile == TILE_PALM_SAPLING ? itemtex::PALM_SAPLING_TEX : itemtex::SPRUCE_SAPLING_TEX) + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        a = q[3] > 127 ? 1.f : 0.f;
                        break;
                    }
                    case TILE_SPRUCE_LEAVES: {  // Nadelholzblätter; ab 1.70 dichter: die meisten Löcher mit dunkleren Nadeln gefüllt
                        const int px = x * 16 / TILE_PX, py = y * 16 / TILE_PX;
                        const uint8_t* q = itemtex::SPRUCE_LEAVES_TEX + (py * 16 + px) * 4;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        a = q[3] > 127 ? 1.f : 0.f;
                        if (a < 0.5f) {  // Löcher teils mit schrägen Nadelstrichen füllen: so dicht wie die anderen Blätter (gut 70 %)
                            const bool d1 = ((px - py + 18) % 3) == 0 && ((px + py) / 2) % 4 != 3;   // Nadeln nach rechts unten
                            const bool d2 = ((px + py) % 3) == 1 && ((px - py + 16) / 2) % 4 != 1;   // Nadeln nach links unten
                            if (d1 || d2) {
                                uint32_t hh = uint32_t(px) * 73856093u ^ uint32_t(py) * 19349663u ^ 0x5f3759dfu;
                                hh ^= hh >> 13; hh *= 0x5bd1e995u; hh ^= hh >> 15;
                                const float d = 0.72f + 0.22f * float(hh & 255u) / 255.f;
                                c = Col{0.21f * d, 0.31f * d, 0.18f * d};
                                a = 1.f;
                            }
                        }
                        break;
                    }
                    case TILE_PALM_LEAVES: {  // Palmblätter mit Löchern (durchsichtige Stellen behalten Blattgrün für die Mip-Stufen)
                        const uint8_t* q = itemtex::PALM_LEAVES_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        a = q[3] > 127 ? 1.f : 0.f;
                        break;
                    }
                    case TILE_GLASS: {
                        c = Col{0.80f, 0.92f, 0.96f};
                        a = 0.f;  // innen durchsichtig
                        if (x == 0 || x == 15 || y == 0 || y == 15) a = 1.f;  // Rahmen
                        if ((x == y && x >= 3 && x <= 5) || (x == 10 && y == 4) || (x == 11 && y == 3)) { a = 1.f; c = Col{1, 1, 1}; }  // Glanz
                        break;
                    }
                    case TILE_CHEST_SIDE: case TILE_CHEST_BACK: case TILE_CHEST_LEFT: case TILE_CHEST_RIGHT: case TILE_CHEST_TOP: case TILE_CHEST_BOTTOM: {
                        // ab 1.41 aus der Vorlage
                        const int order[6] = {TILE_CHEST_SIDE, TILE_CHEST_BACK, TILE_CHEST_LEFT, TILE_CHEST_RIGHT, TILE_CHEST_TOP, TILE_CHEST_BOTTOM};
                        int fi = 0;
                        for (int q2 = 0; q2 < 6; ++q2) if (tile == order[q2]) fi = q2;
                        const uint8_t* q = itemtex::CHEST_FACES[fi] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_TORCH: {  // Stab + Flamme, Rest durchsichtig
                        a = 0.f;
                        c = Col{0, 0, 0};
                        if ((x == 7 || x == 8) && y >= 8) { c = (x == 7) ? Col{0.58f, 0.40f, 0.19f} : Col{0.40f, 0.26f, 0.12f}; a = 1.f; }  // Holzstab
                        if ((x == 7 || x == 8) && y == 7) { c = Col{1.00f, 0.60f, 0.12f}; a = 1.f; }                                         // Flamme unten (orange)
                        if ((x == 7 || x == 8) && y == 6) { c = Col{1.00f, 0.95f, 0.45f}; a = 1.f; }                                         // Flammenspitze (gelb)
                        break;
                    }
                    case TILE_DOOR_LOWER: case TILE_DOOR_UPPER: case TILE_DOOR_BACK_L: case TILE_DOOR_BACK_U: {  // Vorder-/Rückseite 16x32
                        const bool up = tile == TILE_DOOR_UPPER || tile == TILE_DOOR_BACK_U;
                        const uint8_t* src = (tile == TILE_DOOR_LOWER || tile == TILE_DOOR_UPPER) ? itemtex::DOOR_FRONT : itemtex::DOOR_BACK;
                        const int yy = (y * 16 / TILE_PX) + (up ? 0 : 16), xx = x * 16 / TILE_PX;
                        const uint8_t* q = src + (yy * 16 + xx) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_DOOR_LATCH_L: case TILE_DOOR_LATCH_U: case TILE_DOOR_HINGE_L: case TILE_DOOR_HINGE_U: {
                        // Kanten (3 Pixel breit): die Platte liegt an einer Zellseite, daher die Kante an beiden Rändern der Kachel
                        const bool up = tile == TILE_DOOR_LATCH_U || tile == TILE_DOOR_HINGE_U;
                        const uint8_t* src = (tile == TILE_DOOR_LATCH_L || tile == TILE_DOOR_LATCH_U) ? itemtex::DOOR_EDGE_LATCH : itemtex::DOOR_EDGE_HINGE;
                        const int yy = (y * 16 / TILE_PX) + (up ? 0 : 16), xx = x * 16 / TILE_PX;
                        const int col = xx < 3 ? xx : (xx >= 13 ? xx - 13 : 1);
                        const uint8_t* q = src + (yy * 3 + col) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_DOOR_TOP: case TILE_DOOR_BOTTOM: {  // Ober-/Unterseite: Streifen 16x3 am Rand, waagerecht und senkrecht
                        const uint8_t* src = tile == TILE_DOOR_TOP ? itemtex::DOOR_TOP : itemtex::DOOR_BOTTOM;
                        const int xx = x * 16 / TILE_PX, yy = y * 16 / TILE_PX;
                        int r = -1, cc = 0;
                        if (yy < 3) { r = yy; cc = xx; } else if (yy >= 13) { r = yy - 13; cc = xx; }
                        else if (xx < 3) { r = xx; cc = yy; } else if (xx >= 13) { r = xx - 13; cc = yy; }
                        else { r = 1; cc = xx; }
                        const uint8_t* q = src + (r * 16 + cc) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_CLOUD: c = Col{1.f, 1.f, 1.f}; break;  // Wolken: reines Weiß (Schattierung macht der Shader)
                    case TILE_COTTON_LOWER: case TILE_COTTON_UPPER: {  // Baumwollpflanze aus der Vorlage (16x32: oben/unten)
                        const int yy = (y * 16 / TILE_PX) + (tile == TILE_COTTON_LOWER ? 16 : 0), xx = x * 16 / TILE_PX;
                        const uint8_t* q = itemtex::COTTON_PLANT + (yy * 16 + xx) * 4;
                        c = q[3] > 127 ? Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f} : Col{0.36f, 0.48f, 0.24f};
                        a = q[3] > 127 ? 1.f : 0.f;
                        break;
                    }
                    case TILE_COTTON_SPROUT: {  // frisch gesät: kleiner Spross mit zwei Blättchen und einer winzigen weißen Knospe
                        const int xs = x * 16 / TILE_PX, ys = y * 16 / TILE_PX;
                        a = 0.f;
                        c = Col{0.36f, 0.48f, 0.24f};
                        if ((xs == 7 || xs == 8) && ys >= 10) { c = xs == 7 ? Col{0.40f, 0.28f, 0.14f} : Col{0.32f, 0.21f, 0.10f}; a = 1.f; }  // Stiel
                        auto leaf = [&](int cx, int cy) { return std::abs(xs - cx) + std::abs(ys - cy) <= 1 || (xs == cx && std::abs(ys - cy) <= 1); };
                        if (leaf(5, 11) || leaf(10, 10)) { c = (xs + ys) % 3 ? Col{0.38f, 0.56f, 0.24f} : Col{0.30f, 0.45f, 0.18f}; a = 1.f; }
                        if ((xs == 7 || xs == 8) && (ys == 8 || ys == 9)) { c = ys == 8 ? Col{0.96f, 0.95f, 0.92f} : Col{0.84f, 0.82f, 0.78f}; a = 1.f; }  // Knospe
                        if (ys >= 14 && xs >= 5 && xs <= 10) { c = (xs + ys) % 2 ? Col{0.38f, 0.26f, 0.15f} : Col{0.30f, 0.20f, 0.11f}; a = 1.f; }  // aufgelockerte Erde
                        break;
                    }
                    case TILE_MOB_ORANGE: c = scale(Col{0.96f, 0.55f, 0.12f}, 0.92f + 0.12f * ph); break;  // Schnabel
                    case TILE_MOB_DARK: c = Col{0.12f, 0.08f, 0.06f}; break;                             // Nase
                    case TILE_ANTLER: c = scale(Col{0.27f, 0.18f, 0.12f}, 0.8f + 0.35f * ph); break;    // Borsten/Mähne des Wildschweins (dunkelbraun)
                    case TILE_GRAVE: {  // Grabstein: grauer Stein mit eingemeißeltem Kreuz
                        c = STONE_P[1 + pick(0.6f * tn(u, v, 8, S) + 0.4f * ph, 3)];
                        if (x == 0 || y == 0) c = STONE_P[4];
                        if (x == 15 || y == 15) c = STONE_P[0];
                        if ((x >= 7 && x <= 8 && y >= 3 && y <= 12) || (y >= 5 && y <= 6 && x >= 4 && x <= 11)) c = scale(STONE_P[0], 0.7f);
                        break;
                    }
                    case TILE_RESPAWN: {  // Respawnkern: dunkler Stein mit hellerem Rahmen, in der Mitte ein türkiser Kristall.
                        // Eine Kachel für alle Flächen: die Säule zeigt die Mitte (Zeilen 0-11, Spalten 4-11), der Sockel den Rand.
                        const Col RP[4] = {{0.15f, 0.15f, 0.16f}, {0.21f, 0.21f, 0.22f}, {0.27f, 0.27f, 0.28f}, {0.34f, 0.34f, 0.35f}};
                        c = RP[pick(0.5f * tn(u, v, 4, S) + 0.5f * ph, 3)];
                        const bool frame = x <= 1 || x >= 14 || y <= 1 || y >= 13 || x == 4 || x == 11;
                        if (frame) c = scale(Col{0.42f, 0.42f, 0.44f}, 0.9f + 0.2f * ph);
                        if ((x == 0 || y == 0) && !(x == 0 && y == 0)) c = Col{0.55f, 0.55f, 0.57f};
                        if (x >= 6 && x <= 9 && y >= 5 && y <= 8) {  // Kristall
                            c = Col{0.30f, 0.80f, 0.86f};
                            if (x <= 7 && y <= 6) c = Col{0.78f, 0.98f, 1.f};
                            else if (x == 9 || y == 8) c = Col{0.16f, 0.55f, 0.62f};
                        }
                        break;
                    }
                    case TILE_RESPAWN_ICON: {  // Symbol: Sockel mit Säule und einem Kristall (ab 1.32 nur noch einer)
                        static const char* R[16] = {
                            "................",
                            "......LLLL......",
                            ".....LMMMMD.....",
                            ".....LMMMMD.....",
                            ".....LMCCMD.....",
                            ".....LCCCcD.....",
                            ".....LCCccD.....",
                            ".....LMccMD.....",
                            ".....LMMMMD.....",
                            ".....LMMMMD.....",
                            ".LLLLLMMMMDLLLL.",
                            "LMMMMMMMMMMMMMMD",
                            "LMMMMMMMMMMMMMMD",
                            "LMMMMMMMMMMMMMMD",
                            ".DDDDDDDDDDDDDD.",
                            "................"};
                        const char k = R[y][x];
                        a = k == '.' ? 0.f : 1.f;
                        switch (k) {
                            case 'L': c = Col{0.52f, 0.52f, 0.55f}; break;
                            case 'D': c = Col{0.14f, 0.14f, 0.15f}; break;
                            case 'C': c = Col{0.62f, 0.95f, 1.f}; break;
                            case 'c': c = Col{0.25f, 0.70f, 0.78f}; break;
                            default: c = scale(Col{0.27f, 0.27f, 0.29f}, 0.9f + 0.2f * ph);
                        }
                        break;
                    }
                    case TILE_ANVIL_ICON: {  // Amboss von der Seite: breite Arbeitsfläche mit Horn, schmaler Hals, breiter Fuß
                        static const char* A[16] = {
                            "................",
                            "................",
                            "................",
                            "..LLLLLLLLLLLL..",
                            "LLMMMMMMMMMMMMD.",
                            ".DMMMMMMMMMMMMD.",
                            "...DDMMMMMMMDD..",
                            "......MMMD......",
                            "......MMMD......",
                            "......MMMD......",
                            ".....LMMMMD.....",
                            "...LLMMMMMMMD...",
                            "..LMMMMMMMMMMD..",
                            "..DDDDDDDDDDDD..",
                            "................",
                            "................"};
                        const char k = A[y][x];
                        a = k == '.' ? 0.f : 1.f;
                        c = k == 'L' ? Col{0.58f, 0.58f, 0.63f} : (k == 'D' ? Col{0.20f, 0.20f, 0.23f} : scale(Col{0.38f, 0.38f, 0.42f}, 0.92f + 0.14f * ph));
                        break;
                    }
                    case TILE_ANVIL_TOP: case TILE_ANVIL_SIDE: {  // Amboss: dunkles, geschmiedetes Eisen
                        const Col M[4] = {{0.17f, 0.17f, 0.19f}, {0.24f, 0.24f, 0.27f}, {0.30f, 0.30f, 0.33f}, {0.40f, 0.40f, 0.44f}};
                        c = M[pick(0.55f * tn(u, v, 4, S) + 0.45f * ph, 3)];
                        if (tile == TILE_ANVIL_TOP && x >= 3 && x <= 12 && y >= 3 && y <= 12) c = scale(M[3], 0.92f + 0.12f * ph);  // blanke Arbeitsfläche
                        if (x == 0 || y == 0) c = M[3];
                        if (x == 15 || y == 15) c = M[0];
                        break;
                    }
                    case TILE_JUMP: {  // Sprung-Knopf nach Vorlage: dunkle Fläche mit hellem Rahmen, weißer Pfeil nach oben
                        static const char* J[16] = {
                            "..OOOOOOOOOOOO..",
                            ".OBBBBBBBBBBBBO.",
                            "OBIIIIIIIIIIIIbO",
                            "OBIIIIIWwIIIIIbO",
                            "OBIIIIWWwwIIIIbO",
                            "OBIIIWWWwwwIIIbO",
                            "OBIIWWWWwwwwIIbO",
                            "OBIIIIIWwIIIIIbO",
                            "OBIIIIIWwIIIIIbO",
                            "OBIIIIIWwIIIIIbO",
                            "OBIIIIIWwIIIIIbO",
                            "OBIIIIIWwIIIIIbO",
                            "OBIIIIIIIIIIIIbO",
                            "OBbbbbbbbbbbbbbO",
                            ".OOOOOOOOOOOOOO.",
                            "..OOOOOOOOOOOO.."};
                        const char k = J[y][x];
                        a = k == '.' ? 0.f : 1.f;
                        switch (k) {
                            case 'O': c = Col{0.25f, 0.26f, 0.29f}; break;
                            case 'B': c = Col{0.47f, 0.48f, 0.52f}; break;
                            case 'b': c = Col{0.37f, 0.38f, 0.42f}; break;
                            case 'I': c = scale(Col{0.20f, 0.21f, 0.24f}, 0.88f + 0.18f * ph); break;
                            case 'W': c = Col{0.88f, 0.89f, 0.91f}; break;
                            case 'w': c = Col{0.72f, 0.73f, 0.76f}; break;
                            default: c = Col{0, 0, 0};
                        }
                        break;
                    }
                    case TILE_GRAVEL: {  // Kies: ab 1.36 aus der Vorlage
                        const uint8_t* q = itemtex::GRAVEL_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_SAPLING: {  // Setzling: brauner Stiel, grüne Blätter, Rest durchsichtig
                        a = 0.f;
                        c = LEAF_P[1];  // (RGB der durchsichtigen Pixel = Laubgrün, damit Mip-Stufen keinen dunklen Saum bekommen)
                        const float fx = x + 0.5f, fy = y + 0.5f;
                        auto blob = [&](float bx, float by, float r) { return std::hypot(fx - bx, fy - by) < r; };
                        const bool leaf = blob(8.f, 6.5f, 4.6f) || blob(4.6f, 8.8f, 2.8f) || blob(11.4f, 8.8f, 2.8f) ||
                                          blob(8.f, 3.2f, 2.8f) || blob(5.5f, 5.0f, 2.4f) || blob(10.5f, 5.0f, 2.4f);
                        if (leaf && rnd01(x, y, S + 21) < 0.90f) { c = LEAF_P[pick(0.5f * ph + 0.5f * tn(u, v, 4, S), 4)]; a = 1.f; }
                        if ((x == 7 || x == 8) && y >= 9 && y <= 15) { c = (x == 7) ? Col{0.42f, 0.29f, 0.14f} : Col{0.32f, 0.21f, 0.10f}; a = 1.f; }
                        break;
                    }
                    case TILE_ASH: {  // ab 1.43 aus der neuen Vorlage: dunkles Gestein mit rostroten Flecken
                        const uint8_t* q = itemtex::ASH_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_BURNT_BUSH: {  // ab 1.43 Glühstrauch: rote, korallenartige Zweige mit glühenden Spitzen, Rest durchsichtig
                        const char ch = itemtex::GLOW_BUSH[y * 16 / TILE_PX][x * 16 / TILE_PX];
                        a = ch == '.' ? 0.f : 1.f;
                        c = ch == 'D' ? Col{0.33f, 0.07f, 0.05f} : ch == 'R' ? Col{0.58f, 0.13f, 0.09f} : ch == 'O' ? Col{0.92f, 0.36f, 0.14f}
                                      : ch == 'Y' ? Col{1.0f, 0.70f, 0.32f} : Col{0.45f, 0.10f, 0.07f};
                        if (ch == 'R' && ph > 0.7f) c = scale(c, 1.15f);
                        break;
                    }
                    case TILE_LADDER: {  // Leiter: zwei Holme und vier Sprossen, Rest durchsichtig
                        static const Col LP[4] = {{0.36f, 0.24f, 0.12f}, {0.46f, 0.32f, 0.16f}, {0.55f, 0.39f, 0.21f}, {0.63f, 0.46f, 0.26f}};
                        const int q = TILE_PX / 16;
                        const int xs = x / q, ys = y / q;
                        const bool rail = (xs >= 2 && xs <= 3) || (xs >= 12 && xs <= 13);
                        const bool rung = (xs > 3 && xs < 12) && (ys % 4 == 1 || ys % 4 == 2);
                        c = LP[pick(0.6f * ph + 0.4f * tn(u, v, 8, S), 4)];
                        if (xs == 3 || xs == 13 || (rung && ys % 4 == 2)) c = scale(c, 0.75f);  // Schattenkanten
                        a = (rail || rung) ? 1.f : 0.f;
                        break;
                    }
                    case TILE_LAVA: {  // ab 1.53 nach der Vorlage (wird beim Zeichnen über das Glühen warm getönt)
                        const uint8_t* q = itemtex::LAVA_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                        break;
                    }
                    case TILE_BEDROCK: {  // Grundgestein: fast schwarz mit hellen und dunklen Flecken
                        int i = pick(0.5f * ph + 0.5f * tn(u, v, 4, S), 5);
                        c = BEDROCK_P[i];
                        break;
                    }
                    default: {  // Erze: Stein + einzelne Erzklumpen im Inneren der Kachel (nicht am Rand)
                        c = stoneCol(x, y, u, v);
                        int k = tile - TILE_COAL;
                        if (k < 0 || k >= 7) break;  // ab 1.91: keine Erzkachel (wird später eigens gezeichnet); vorher Lesen hinter der Maske
                        if (const uint8_t m = oreMask[size_t(k) * NPX + y * TILE_PX + x]) {
                            const float r = rnd01(x, y, S + 9);
                            int i = m - 1;                          // Rand dunkel, innen Mittelton, Glanz hell
                            if (m == 2 && r < 0.15f) i = 0;         // ein paar dunkle Pixel im Inneren
                            c = ORE_P[k][i];
                        }
                        break;
                    }
                }
                int ax = (tile % ATLAS_N) * TILE_PX + x, ay = (tile / ATLAS_N) * TILE_PX + y;
                uint8_t* p = &px[(size_t(ay) * ATLAS_PX + ax) * 4];
                auto to8 = [](float f) { return (uint8_t)(std::min(1.f, std::max(0.f, f)) * 255.f + 0.5f); };
                p[0] = to8(c.r); p[1] = to8(c.g); p[2] = to8(c.b); p[3] = to8(a);
            }

    // ab 2.36 alle Rinden etwa gleich hell (mittlere Helligkeit um 80 von 255): Nadel- und Azurholz waren viel dunkler als Eiche
    // und Palme und wirkten im Schatten fast schwarz
    for (const auto& tk : {std::pair<int, float>{TILE_SPRUCE_SIDE, 1.62f}, std::pair<int, float>{TILE_AZURE_LOG_SIDE, 1.49f}})
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                uint8_t* q = &px[(size_t((tk.first / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tk.first % ATLAS_N) * TILE_PX + x) * 4];
                for (int c = 0; c < 3; ++c) q[c] = uint8_t(std::min(255.f, q[c] * tk.second + 0.5f));
            }

    // Rubinwald: Kacheln aus den normalen umfärben (Helligkeit bleibt, Farbton wird ein gedecktes Rot)
    {
        auto P = [&](int tile, int x, int y) { return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4]; };
        auto derive = [&](int dst, int src, auto fn) {
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* s = P(src, x, y);
                    uint8_t* d = P(dst, x, y);
                    float r = s[0] / 255.f, g = s[1] / 255.f, b = s[2] / 255.f, al = s[3] / 255.f;
                    fn(x, y, r, g, b, al);
                    auto to8 = [](float f) { return (uint8_t)(std::min(1.f, std::max(0.f, f)) * 255.f + 0.5f); };
                    d[0] = to8(r); d[1] = to8(g); d[2] = to8(b); d[3] = to8(al);
                }
        };
        auto lum = [](float r, float g, float b) { return 0.30f * r + 0.59f * g + 0.11f * b; };
        auto softRed = [&](float& r, float& g, float& b) {  // Laub: gedecktes Rot (nicht zu kräftig)
            const float l = lum(r, g, b);
            r = 0.12f + 0.95f * l; g = 0.07f + 0.50f * l; b = 0.08f + 0.47f * l;
        };
        auto grassRed = [&](float& r, float& g, float& b) {  // Gras: noch weicher, eher altrosa
            const float l = lum(r, g, b);
            r = 0.10f + 0.98f * l; g = 0.10f + 0.62f * l; b = 0.09f + 0.56f * l;
        };
        auto bark = [&](float& r, float& g, float& b) { const float l = lum(r, g, b); r = 0.15f + 0.88f * l; g = 0.085f + 0.53f * l; b = 0.083f + 0.51f * l; };  // ab 2.36 so hell wie Eichenrinde
        auto redWood = [&](float& r, float& g, float& b) { const float l = lum(r, g, b); r = 0.22f + 0.78f * l; g = 0.06f + 0.24f * l; b = 0.07f + 0.22f * l; };
        derive(TILE_RUBY_GRASS_TOP, TILE_GRASS_TOP, [&](int, int, float& r, float& g, float& b, float&) { grassRed(r, g, b); });
        derive(TILE_RUBY_GRASS_SIDE, TILE_GRASS_SIDE, [&](int, int, float& r, float& g, float& b, float&) { if (g > r * 1.04f) grassRed(r, g, b); });
        derive(TILE_RUBY_LOG_SIDE, TILE_WOOD_SIDE, [&](int, int, float& r, float& g, float& b, float&) { bark(r, g, b); });
        derive(TILE_RUBY_LOG_TOP, TILE_WOOD_TOP, [&](int x, int y, float& r, float& g, float& b, float&) {
            const float d = std::max(std::fabs(x + 0.5f - TILE_PX * 0.5f), std::fabs(y + 0.5f - TILE_PX * 0.5f)) * 16.f / TILE_PX;
            if (d < 6.6f) redWood(r, g, b); else bark(r, g, b);  // innen rotes Holz, außen die dunkle Rinde
        });
        derive(TILE_RUBY_LEAVES, TILE_LEAVES, [&](int, int, float& r, float& g, float& b, float&) { softRed(r, g, b); });
        derive(TILE_RUBY_PLANKS, TILE_PLANKS, [&](int, int, float& r, float& g, float& b, float&) {
            const float l = lum(r, g, b); r = 0.14f + 0.92f * l; g = 0.05f + 0.40f * l; b = 0.06f + 0.36f * l;  // rotbraun
        });
        derive(TILE_RUBY_ORE, TILE_DIAMOND, [&](int, int, float& r, float& g, float& b, float&) {
            if (b - r > 0.10f) { const float l = lum(r, g, b); r = std::min(1.f, 0.30f + 1.10f * l); g = 0.04f + 0.22f * l; b = 0.08f + 0.30f * l; }  // Kristalle rot
        });
        derive(TILE_RUBY_SAPLING, TILE_SAPLING, [&](int, int, float& r, float& g, float& b, float& al) {
            if (al < 0.5f || g > r) softRed(r, g, b); else bark(r, g, b);
        });
        {   // ab 1.60 Goldholz: dunkelbraune Rinde, innen gelbes Holz, gelbes Laub, gelbe Bretter (gleiche Muster wie die Eiche)
            auto bark2 = [&](float& r, float& g, float& b) { const float l = lum(r, g, b); r = 0.145f + 0.80f * l; g = 0.10f + 0.58f * l; b = 0.072f + 0.41f * l; };  // ab 2.36 heller
            auto goldWood = [&](float& r, float& g, float& b) { const float l = lum(r, g, b); r = 0.30f + 0.80f * l; g = 0.22f + 0.62f * l; b = 0.04f + 0.20f * l; };
            auto goldLeaf = [&](float& r, float& g, float& b) { const float l = lum(r, g, b); r = 0.28f + 1.05f * l; g = 0.21f + 0.82f * l; b = 0.02f + 0.10f * l; };
            derive(TILE_GOLD_LOG_SIDE, TILE_WOOD_SIDE, [&](int, int, float& r, float& g, float& b, float&) { bark2(r, g, b); });
            derive(TILE_GOLD_LOG_TOP, TILE_WOOD_TOP, [&](int x, int y, float& r, float& g, float& b, float&) {
                const float d = std::max(std::fabs(x + 0.5f - TILE_PX * 0.5f), std::fabs(y + 0.5f - TILE_PX * 0.5f)) * 16.f / TILE_PX;
                if (d < 6.6f) goldWood(r, g, b); else bark2(r, g, b);
            });
            derive(TILE_GOLD_LEAVES, TILE_LEAVES, [&](int, int, float& r, float& g, float& b, float&) { goldLeaf(r, g, b); });
            derive(TILE_GOLD_PLANKS, TILE_PLANKS, [&](int, int, float& r, float& g, float& b, float&) {
                const float l = lum(r, g, b); r = 0.24f + 0.88f * l; g = 0.18f + 0.68f * l; b = 0.05f + 0.24f * l;
            });
            derive(TILE_GOLD_SAPLING, TILE_SAPLING, [&](int, int, float& r, float& g, float& b, float& al) {
                if (al < 0.5f || g > r) goldLeaf(r, g, b); else bark2(r, g, b);
            });
        }
        for (int k = 0; k < 12; ++k)  // ab 1.53 Geist (mit durchsichtigen Fransen)
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = itemtex::GHOST_TEX[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                    uint8_t* d = P(TILE_GH_HF + k, x, y);
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = k == 11 ? 0 : q[3];  // Körperunterseite offen: die Fransen hängen frei
                }
        // ab 1.54 Phantomfackel: wie die Fackel, die Flamme hellblau
        derive(TILE_PHANTOM_TORCH, TILE_TORCH, [&](int x, int y, float& r, float& g, float& b, float&) {
            if ((x == 7 || x == 8) && y == 7) { r = 0.45f; g = 0.78f; b = 1.00f; }
            if ((x == 7 || x == 8) && y == 6) { r = 0.82f; g = 0.95f; b = 1.00f; }
        });
        {   // ab 1.58 verbrannte Erde nach der Vorlage (ersetzt den Ascheblock): oben, Seite (unten wie Erde)
            const int dst[2] = {TILE_ASH, TILE_BURNT_SIDE};
            for (int k = 0; k < 2; ++k)
                for (int y = 0; y < TILE_PX; ++y)
                    for (int x = 0; x < TILE_PX; ++x) {
                        const uint8_t* q = itemtex::BURNT_EARTH_TEX[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                        uint8_t* d = P(dst[k], x, y);
                        d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
                        // Seite (ab 1.59 neue Vorlage): wo die Vorlage der Grasseite entspricht (Erdteil), genau deren Pixel,
                        // damit Gras und verbrannte Erde nebeneinander keinen Schnitt zeigen; anders ist nur der graue Ascherand
                        if (k == 1) {
                            const uint8_t* g = P(TILE_GRASS_SIDE, x, y);
                            const int dd = std::max(std::abs(int(q[0]) - g[0]), std::max(std::abs(int(q[1]) - g[1]), std::abs(int(q[2]) - g[2])));
                            if (dd <= 22) { d[0] = g[0]; d[1] = g[1]; d[2] = g[2]; }
                        }
                    }
        }
        {   // ab 1.59 Zaun, Zauntor, Glasscheiben, Glas (nach den Vorlagen)
            auto put = [&](int tile, int x, int y, const uint8_t* q, int a) { uint8_t* d = P(tile, x, y); d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = uint8_t(a); };
            const uint8_t clear[3] = {90, 64, 40};
            for (int t : {int(TILE_FENCE), int(TILE_FENCE_TOP), int(TILE_FENCE_ICON), int(TILE_GATE), int(TILE_GATE_ICON)})
                for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) put(t, x, y, clear, 0);
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint8_t* pn = itemtex::FENCE_PANEL_TEX + (y * 16 + x) * 4;
                    put(TILE_FENCE_ICON, x, y, pn, pn[3]);                       // Symbol: Feld mit beiden Pfosten
                    // Zaunkachel: Mitte (6..9) Pfosten, links/rechts das Flechtwerk so verschoben, dass es über die Blockgrenze
                    // weiterläuft (rechte Hälfte des Felds links, linke Hälfte rechts)
                    if (x >= 6 && x < 10) put(TILE_FENCE, x, y, itemtex::FENCE_POST_TEX + (y * 4 + (x - 6)) * 3, 255);
                    else {
                        const int sx = x < 6 ? x + 8 : x - 8;                        // 0..5 <- 8..13, 10..15 <- 2..7
                        const uint8_t* w = itemtex::FENCE_PANEL_TEX + (y * 16 + sx) * 4;
                        put(TILE_FENCE, x, y, w, w[3]);
                    }
                    const uint8_t stick[3] = {120, 84, 52};
                    if (x >= 6 && x < 10 && y >= 6 && y < 10) put(TILE_FENCE_TOP, x, y, itemtex::FENCE_TOP_TEX + ((y - 6) * 4 + (x - 6)) * 3, 255);
                    else put(TILE_FENCE_TOP, x, y, stick, 255);
                    // Tor: Vorderseite oben bündig (Zeilen 0..12), Kanten als Streifen
                    if (y < 13) { const uint8_t* g = itemtex::GATE_TEX + (y * 16 + x) * 4; put(TILE_GATE, x, y, g, g[3]); put(TILE_GATE_ICON, x, y + 2, g, g[3]); }
                    put(TILE_GATE_TOPX, x, y, itemtex::GATE_TOP_TEX + ((y & 1) * 16 + x) * 3, 255);
                    put(TILE_GATE_TOPZ, x, y, itemtex::GATE_TOP_TEX + ((x & 1) * 16 + y) * 3, 255);
                    put(TILE_GATE_END, x, y, itemtex::GATE_SIDE_TEX + (std::min(y, 12) * 2 + (x & 1)) * 3, 255);
                    // Glas: ganzer Rahmen; Scheiben in 16 Varianten (Bit 1 links, 2 rechts, 4 oben, 8 unten: dort Rahmen)
                    const uint8_t* gl = itemtex::GLASS_FRAME_TEX + (y * 16 + x) * 4;
                    put(TILE_GLASS, x, y, gl, gl[3]);
                    put(TILE_PANE_EDGE, x, y, itemtex::GLASS_FRAME_TEX + x * 4, 255);  // Metall (oberste Rahmenzeile)
                    {   // Symbol der Scheibe: schmal (10 Pixel breit), damit es sich vom Glasblock unterscheidet
                        const int sx = x >= 3 && x <= 12 ? std::min(15, (x - 3) * 16 / 10 + ((x == 12) ? 1 : 0)) : -1;
                        if (sx < 0) put(TILE_PANE_ICON, x, y, clear, 0);
                        else { const uint8_t* q = itemtex::GLASS_FRAME_TEX + (y * 16 + (x == 12 ? 15 : sx)) * 4; put(TILE_PANE_ICON, x, y, q, q[3]); }
                    }
                    for (int v = 0; v < 16; ++v) {
                        const bool L = v & 1, R = v & 2, T = v & 4, B = v & 8;
                        bool frame = (x == 0 && L) || (x == 15 && R) || (y == 0 && T) || (y == 15 && B);
                        // innere Eckschrägen nur, wo beide angrenzenden Rahmenteile da sind
                        if ((x == 1 || x == 14) && (y == 1 || y == 14)) frame = (x == 1 ? L : R) && (y == 1 ? T : B);
                        const bool ring = x == 0 || x == 15 || y == 0 || y == 15 || ((x == 1 || x == 14) && (y == 1 || y == 14));
                        put(TILE_PANE0 + v, x, y, gl, ring ? (frame ? 255 : 0) : gl[3]);
                    }
                }
        }
        for (int k = 0; k < 6; ++k)  // ab 1.54 Phantomtruhe nach der Vorlage
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = itemtex::PH_CHEST_TEX[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 3;
                    uint8_t* d = P(TILE_PH_CHEST_FRONT + k, x, y);
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
                }
        derive(TILE_AZURITE_ORE, TILE_DIAMOND, [&](int, int, float& r, float& g, float& b, float&) {  // ab 1.52: Kristalle tief königsblau
            if (b - r > 0.10f) { const float l = lum(r, g, b); r = 0.02f + 0.30f * l; g = 0.06f + 0.50f * l; b = std::min(1.f, 0.30f + 0.95f * l); }
        });
        derive(TILE_AZURE_SAPLING, TILE_SAPLING, [&](int, int, float& r, float& g, float& b, float& al) {  // ab 1.52: blaues Laub, dunkler Stamm
            const float l = lum(r, g, b);
            if (al < 0.5f || g > r) { r = 0.08f + 0.55f * l; g = 0.16f + 0.95f * l; b = 0.24f + 1.20f * l; }
            else { r = 0.10f + 0.45f * l; g = 0.08f + 0.36f * l; b = 0.08f + 0.40f * l; }
        });
        // ab 1.49: Nadelholz-Stirnseite = Jahresringe des Palmenstamms in den Farben der Nadelholzbretter, Rand = Rinde;
        derive(TILE_SPRUCE_TOP, TILE_PALM_TOP, [&](int x, int y, float& r, float& g, float& b, float&) {
            const float l = lum(r, g, b);
            const int d = std::max(std::abs(2 * x + 1 - TILE_PX), std::abs(2 * y + 1 - TILE_PX)) * 8 / TILE_PX;  // 0..7 vom Mittelpunkt
            if (d >= 7) { r = 0.20f + 0.25f * l; g = 0.14f + 0.18f * l; b = 0.09f + 0.10f * l; }        // Rinde
            else { r = 0.16f + 0.62f * l; g = 0.10f + 0.42f * l; b = 0.06f + 0.26f * l; }              // Holz
        });
    }

    // Item-Symbole (16x16-Sprites mit Alpha): 0 Stock, 1 Kohle, 2 Eisenbarren, 3 Goldbarren, 4 Diamant,
    // 5-8 Spitzhacke, 9-12 Axt, 13-16 Schaufel (je Holz, Stein, Eisen, Diamant)
    {
        const int NI = 144;  // 140-143 Voltaritwerkzeuge; 117-139 ab 1.67 (siehe unten); 116 ab 1.66: Kletterkrallen; 115 ab 1.63: Quallengelee; 114 ab 1.62: Wildgrassamen  // 106 Asche (1.58), 107 gelbe Grassamen (1.60), 108-113 ab 1.61 (Feder, Federkette, Steinschleuder, kleiner Stein, Stoff, Ballon)
         // ab 1.52: 89-91 Grassamen, 92 Azurit, 93-96 Azuritwerkzeuge, 97-100 Azuritrüstung, 101-104 Schattenwerkzeuge; 105 Ektoplasma (1.54)
        auto setPx = [&](int idx, int x, int y, Col c) {
            if (x < 0 || y < 0 || x >= TILE_PX || y >= TILE_PX) return;
            int tile = TILE_ITEM0 + idx;
            int ax = (tile % ATLAS_N) * TILE_PX + x, ay = (tile / ATLAS_N) * TILE_PX + y;
            uint8_t* p = &px[(size_t(ay) * ATLAS_PX + ax) * 4];
            auto to8 = [](float f) { return (uint8_t)(std::min(1.f, std::max(0.f, f)) * 255.f + 0.5f); };
            p[0] = to8(c.r); p[1] = to8(c.g); p[2] = to8(c.b); p[3] = 255;
        };
        for (int idx = 0; idx < NI; ++idx)  // erst alles durchsichtig
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    int tile = TILE_ITEM0 + idx, ax = (tile % ATLAS_N) * TILE_PX + x, ay = (tile / ATLAS_N) * TILE_PX + y;
                    uint8_t* p = &px[(size_t(ay) * ATLAS_PX + ax) * 4];
                    p[0] = p[1] = p[2] = 0; p[3] = 0;
                }
        const Col HL{0.58f, 0.40f, 0.20f}, HD{0.38f, 0.25f, 0.12f};  // Griff hell/dunkel
        auto handle = [&](int idx, int x0, int x1) {
            for (int x = x0; x <= x1; ++x) { setPx(idx, x, 15 - x, HL); setPx(idx, x, 16 - x, HD); }
        };
        handle(0, 2, 13);  // Stock

        // Kohle: unregelmäßiger dunkler Brocken
        {
            static const Col CP[3] = {{0.07f, 0.07f, 0.08f}, {0.15f, 0.15f, 0.16f}, {0.30f, 0.30f, 0.33f}};
            for (int y = 2; y < 14; ++y)
                for (int x = 2; x < 14; ++x) {
                    float d = std::hypot(x - 7.5f, y - 8.f), thr = 4.0f + 1.3f * rnd01(x, y, 9300);
                    if (d >= thr && d >= 3.3f) continue;  // kompakter Brocken ohne Löcher
                    float t = rnd01(x, y, 9301);
                    int i = t < 0.30f ? 0 : (t < 0.80f ? 1 : 2);
                    if (x + y < 12) i = std::min(2, i + 1);  // Licht von links oben
                    setPx(1, x, y, CP[i]);
                }
        }
        // Barren
        auto ingot = [&](int idx, Col main, Col light, Col dark) {
            for (int x = 4; x <= 13; ++x) setPx(idx, x, 5, light);
            for (int x = 3; x <= 12; ++x) setPx(idx, x, 6, light);
            for (int y = 7; y <= 12; ++y) for (int x = 2; x <= 11; ++x) setPx(idx, x, y, y == 12 ? dark : main);
            for (int y = 7; y <= 11; ++y) { setPx(idx, 12, y, dark); if (y <= 10) setPx(idx, 13, y - 1, dark); }
            setPx(idx, 5, 8, light); setPx(idx, 6, 8, light);
        };
        ingot(2, Col{0.78f, 0.78f, 0.80f}, Col{0.93f, 0.93f, 0.95f}, Col{0.52f, 0.52f, 0.56f});
        ingot(3, Col{0.96f, 0.78f, 0.16f}, Col{1.00f, 0.93f, 0.50f}, Col{0.72f, 0.52f, 0.06f});
        // Diamant: Raute mit Facetten
        for (int y = 2; y < 14; ++y)
            for (int x = 2; x < 14; ++x) {
                if (std::fabs(x - 7.5f) * 0.85f + std::fabs(y - 7.5f) > 5.4f) continue;
                Col c{0.30f, 0.86f, 0.88f};
                if (y < 7) c = Col{0.62f, 0.97f, 0.98f};
                else if (x > 7 && y > 8) c = Col{0.14f, 0.62f, 0.68f};
                setPx(4, x, y, c);
            }
        setPx(4, 6, 4, Col{1, 1, 1}); setPx(4, 5, 5, Col{1, 1, 1});
        // ab 1.89 Feueropal: länglicher, feuriger Kristall (orange, Lichtseite goldgelb, Schattenseite glutrot)
        for (int y = 1; y < 15; ++y)
            for (int x = 3; x < 13; ++x) {
                if (std::fabs(x - 7.5f) * 1.25f + std::fabs(y - 7.5f) * 0.72f > 5.2f) continue;
                Col c{0.94f, 0.42f, 0.08f};
                if (x < 7 && y < 9) c = Col{1.00f, 0.76f, 0.28f};        // Lichtseite
                else if (x > 8 || y > 10) c = Col{0.62f, 0.12f, 0.05f};  // Schattenseite
                setPx(17, x, y, c);
            }
        // Glasit (37): unregelmäßiger, hellgrüner Erzbrocken mit glasigen Lichtpunkten
        {
            static const Col GP[3] = {{0.20f, 0.52f, 0.20f}, {0.42f, 0.82f, 0.38f}, {0.70f, 0.98f, 0.64f}};
            for (int y = 2; y < 14; ++y)
                for (int x = 2; x < 14; ++x) {
                    const float d = std::hypot(x - 7.5f, (y - 8.f) * 1.1f), thr = 5.0f + 1.2f * rnd01(x, y, 9400);
                    if (d >= thr && d >= 3.5f) continue;
                    const float t = rnd01(x, y, 9401);
                    int i = t < 0.30f ? 0 : (t < 0.85f ? 1 : 2);
                    if (x + y < 12) i = std::min(2, i + 1);
                    setPx(37, x, y, GP[i]);
                }
            setPx(37, 6, 5, Col{0.92f, 1.f, 0.90f}); setPx(37, 9, 7, Col{0.92f, 1.f, 0.90f});
        }
        // Frostium (45): Büschel aus drei weißen Eiskristallen (spitze Säulen), hinten links/rechts kleiner, vorne der große
        {
            // Kristall: langgezogenes Sechseck um die Achse (Winkel a gegen die Senkrechte), oben und unten spitz
            auto shard = [&](float cx, float cy, float a, float L, float w) {
                const float dx0 = std::sin(a), dy0 = -std::cos(a), px0 = std::cos(a), py0 = std::sin(a);
                for (int y = 0; y < TILE_PX; ++y)
                    for (int x = 0; x < TILE_PX; ++x) {
                        const float rx = x + 0.5f - cx, ry = y + 0.5f - cy;
                        const float u = rx * dx0 + ry * dy0, v = rx * px0 + ry * py0;
                        if (std::fabs(v) > w || std::fabs(u) > L - std::fabs(v) * 1.3f) continue;
                        Col col{0.88f, 0.94f, 1.f};                                  // Mitte: weiß mit Hauch Eisblau
                        if (v < -w * 0.15f) col = Col{1.f, 1.f, 1.f};                // Lichtseite
                        if (v > w * 0.35f) col = Col{0.64f, 0.78f, 0.93f};           // Schattenseite
                        if (std::fabs(v) > w - 0.8f || std::fabs(u) > L - std::fabs(v) * 1.3f - 0.9f) col = Col{0.44f, 0.60f, 0.83f};  // Umriss
                        setPx(45, x, y, col);
                    }
            };
            shard(4.6f, 10.0f, -0.50f, 4.4f, 1.7f);   // links, nach links geneigt
            shard(11.4f, 9.6f, 0.45f, 4.8f, 1.8f);    // rechts, nach rechts geneigt
            shard(8.0f, 7.8f, 0.0f, 6.6f, 2.4f);      // vorne, groß und gerade
            setPx(45, 7, 4, Col{1.f, 1.f, 1.f}); setPx(45, 7, 5, Col{1.f, 1.f, 1.f});
        }
        // Angel (82), Bernstein (83), Fisch (84), gebratener Fisch (85), Bernsteinkette (86) aus der Vorlage
        {
            // ab 1.44 dazu goldenes Kreuz (87) und Kreuzkette (88)
            const uint8_t* SRC[7] = {itemtex::FISHING_ROD, itemtex::AMBER, itemtex::FISH, itemtex::COOKED_FISH, itemtex::NECKLACE,
                                     itemtex::GOLD_CROSS, itemtex::CROSS_NECKLACE};
            for (int k = 0; k < 7; ++k)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const uint8_t* q = SRC[k] + (y * 16 + x) * 4;
                        if (q[3] < 128) continue;
                        setPx(82 + k, x * TILE_PX / 16, y * TILE_PX / 16, Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f});
                    }
        }
        // Leder (78), Garn (79), Rucksack (81) aus der Vorlage; Baumwollsamen (80): ein paar helle Körner mit Flaum
        {
            const uint8_t* SRC[3] = {itemtex::LEATHER, itemtex::YARN, itemtex::BACKPACK};
            const int IDX[3] = {78, 79, 81};
            for (int k = 0; k < 3; ++k)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const uint8_t* q = SRC[k] + (y * 16 + x) * 4;
                        if (q[3] < 128) continue;
                        setPx(IDX[k], x * TILE_PX / 16, y * TILE_PX / 16, Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f});
                    }
            // Baumwollsamen: drei tropfenförmige braune Samen mit hellem Flaum an der Spitze
            static const char* SEED[16] = {
                "................", "................", "........w.......", ".......wKw......", "...w...KbK......", "..wKw.KbbbK.....",
                "..KbK.KbhbK.....", ".KbhbKKbbbK.....", ".KbbbK.KbK......", ".KbbbK..K..w....", "..KbK......wKw..", "...K.......KbK..",
                ".........KKbhbK.", ".........KbbbbK.", "..........KbbK..", "...........KK..."};
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const char ch = SEED[y][x];
                    if (ch == '.') continue;
                    const Col col = ch == 'K' ? Col{0.22f, 0.14f, 0.07f} : ch == 'b' ? Col{0.52f, 0.36f, 0.20f} : ch == 'h' ? Col{0.70f, 0.52f, 0.32f} : Col{0.96f, 0.95f, 0.92f};
                    setPx(80, x * TILE_PX / 16, y * TILE_PX / 16, col);
                }
            // ab 1.52 Grassamen (89 Gras, 90 Rubingras, 91 Azurgras): dieselben Körner in der Farbe des Grases, mit hellem Keim
            static const Col SD[3][3] = {{{0.16f, 0.30f, 0.08f}, {0.36f, 0.62f, 0.20f}, {0.62f, 0.86f, 0.40f}},
                                         {{0.34f, 0.08f, 0.12f}, {0.74f, 0.30f, 0.36f}, {0.94f, 0.62f, 0.66f}},
                                         {{0.08f, 0.20f, 0.32f}, {0.30f, 0.56f, 0.74f}, {0.62f, 0.86f, 0.98f}}};
            for (int k = 0; k < 3; ++k)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const char ch = SEED[y][x];
                        if (ch == '.') continue;
                        const Col col = ch == 'K' ? SD[k][0] : ch == 'b' ? SD[k][1] : SD[k][2];
                        setPx(89 + k, x * TILE_PX / 16, y * TILE_PX / 16, col);
                    }
        }
        // Chitin (76) und Chitinverband (77): aus der Vorlage (mit Alpha)
        for (int k = 0; k < 2; ++k)
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint8_t* q = (k == 0 ? itemtex::CHITIN : itemtex::BANDAGE) + (y * 16 + x) * 4;
                    if (q[3] < 128) continue;
                    setPx(76 + k, x * TILE_PX / 16, y * TILE_PX / 16, Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f});
                }
        // Asche (106, ab 1.58) nach der Vorlage
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint8_t* q = itemtex::ASH_ITEM_TEX + (y * 16 + x) * 4;
                if (q[3] < 128) continue;
                setPx(106, x * TILE_PX / 16, y * TILE_PX / 16, Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f});
            }
        // ab 1.61: Feder (108), Federkette (109), Steinschleuder (110), kleiner Stein (111), Stoff (112), Heißluftballon (113)
        {
            const uint8_t* SRC[6] = {itemtex2::FEATHER_TEX, itemtex2::FEATHER_NECKLACE_TEX, itemtex2::SLINGSHOT_TEX, itemtex2::PEBBLE_TEX,
                                     itemtex2::CLOTH_TEX, itemtex2::BALLOON_ICON_TEX};
            for (int k = 0; k < 6; ++k)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const uint8_t* q = SRC[k] + (y * 16 + x) * 4;
                        if (q[3] < 128) continue;
                        setPx(108 + k, x * TILE_PX / 16, y * TILE_PX / 16, Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f});
                    }
        }
        // Ektoplasma (105, ab 1.54) nach der Vorlage
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint8_t* q = itemtex::ECTOPLASM_TEX + (y * 16 + x) * 4;
                if (q[3] < 128) continue;
                setPx(105, x * TILE_PX / 16, y * TILE_PX / 16, Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f});
            }
        // Azurit (92, ab 1.52): länglicher, sechseckiger Kristall in tiefem Königsblau mit hellblauer Lichtkante, kleiner Nebenkristall
        {
            auto crystal = [&](float cx, float cy, float hw, float hh) {
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const float dx = std::fabs(x + 0.5f - cx), dy = std::fabs(y + 0.5f - cy);
                        if (dx > hw || dy > hh - dx * 0.9f) continue;  // Sechseck: oben und unten spitz
                        Col c{0.10f, 0.22f, 0.70f};
                        if (x + 0.5f < cx - hw * 0.35f) c = Col{0.36f, 0.54f, 1.00f};        // Lichtseite
                        else if (x + 0.5f > cx + hw * 0.35f) c = Col{0.04f, 0.08f, 0.36f};   // Schattenseite
                        if (dx > hw - 0.9f || dy > hh - dx * 0.9f - 0.9f) c = Col{0.02f, 0.04f, 0.20f};  // Umriss
                        setPx(92, x, y, c);
                    }
            };
            crystal(11.f, 10.5f, 2.6f, 4.6f);
            crystal(6.8f, 8.f, 3.6f, 7.2f);
            setPx(92, 5, 4, Col{0.80f, 0.90f, 1.f}); setPx(92, 5, 5, Col{0.80f, 0.90f, 1.f});
        }
        // Rubin (67): geschliffener Stein, Achteck mit Tafel oben, Licht links oben
        for (int y = 2; y < 14; ++y)
            for (int x = 2; x < 14; ++x) {
                const float dx = std::fabs(x + 0.5f - 8.f), dy = std::fabs(y + 0.5f - 8.f);
                if (dx > 5.5f || dy > 5.0f || dx + dy > 8.0f) continue;
                Col c{0.80f, 0.10f, 0.17f};
                if (dx + dy > 6.8f || dx > 4.6f || dy > 4.2f) c = (x + y < 15) ? Col{0.95f, 0.30f, 0.36f} : Col{0.46f, 0.03f, 0.08f};  // Facettenrand
                else if (dx < 2.6f && dy < 2.3f) c = Col{0.92f, 0.22f, 0.28f};                                                     // Tafel
                setPx(67, x, y, c);
            }
        setPx(67, 6, 5, Col{1.f, 0.85f, 0.86f}); setPx(67, 7, 5, Col{1.f, 0.85f, 0.86f}); setPx(67, 6, 6, Col{1.f, 0.70f, 0.72f});
        setPx(17, 6, 3, Col{1.f, 0.95f, 0.70f}); setPx(17, 5, 5, Col{1.f, 0.95f, 0.70f}); setPx(17, 6, 4, Col{1.f, 0.86f, 0.46f});  // Glanzpunkte (ab 1.89 goldgelb statt violett)

        // Werkzeuge und Schwerter nach der Vorlage (graue Pixelvorlage mit schwarzem Umriss), eingefärbt je Material:
        // Kopf/Klinge in den Farben des Materials, Stiel und Griff aus Holz. Zeichen: K Umriss, 1-4 dunkel -> hell, . leer.
        {
            static const char* PICK[16] = {
                ".....KKK........", "....K443K.......", "....K3223K......", "...K3KKK33KK....", "..K3K...K343K...", "...K.....K32K...",
                "........K1K33K..", ".......K3K.K33K.", "......K3K...K43K", ".....K1K....K42K", "....K3K.....K32K", "...K3K.....K3KK.",
                "..K1K.....K3K...", ".K3K.......K....", "K3K.............", ".K.............."};
            static const char* SWORD[16] = {
                "..............K.", ".............K3K", "...........KK4K.", "..........K442K.", ".........K432K..", "........K432K...",
                "...K...K432K....", "..K3K.K432K.....", "...K3K432K......", "....K312K.......", "....K33K........", "...K3KK3K.......",
                ".KK1K..K3K......", "K43K....K.......", "K32K............", ".KK............."};
            static const char* AXE[16] = {
                ".........KK.....", "........K43K....", ".......K432K....", "......K4332K....", ".....K433323K...", ".....K322233K...",
                "......KKK13K....", ".......K3KK.....", "......K3K.......", ".....K1K........", "....K3K.........", "...K3K..........",
                "..K1K...........", ".K3K............", "K3K.............", ".K.............."};
            static const char* SHOVEL[16] = {
                "............KKK.", "...........K443K", "..........K4332K", ".........K43332K", ".........K3332K.", ".........K332K..",
                "........K1KKK...", ".......K3K......", "......K3K.......", ".....K1K........", "....K3K.........", "...K3K..........",
                "..K1K...........", ".K3K............", "K3K.............", ".K.............."};
            // Materialfarben (dunkel, mittel, hell): Holz, Stein, Eisen, Gold, Diamant, Feueropal, Glasit, Frostium
            static const Col MD[11] = {{0.40f, 0.28f, 0.14f}, {0.36f, 0.36f, 0.39f}, {0.55f, 0.55f, 0.60f}, {0.70f, 0.50f, 0.06f},
                                      {0.12f, 0.58f, 0.64f}, {0.56f, 0.10f, 0.04f}, {0.20f, 0.52f, 0.18f}, {0.34f, 0.54f, 0.80f}, {0.46f, 0.04f, 0.09f}, {0.03f, 0.03f, 0.035f}, {0.04f, 0.07f, 0.34f}};
            static const Col MM[11] = {{0.60f, 0.44f, 0.24f}, {0.54f, 0.54f, 0.57f}, {0.80f, 0.80f, 0.84f}, {0.96f, 0.80f, 0.20f},
                                      {0.32f, 0.88f, 0.90f}, {0.92f, 0.40f, 0.07f}, {0.46f, 0.86f, 0.40f}, {0.70f, 0.86f, 0.98f}, {0.82f, 0.12f, 0.19f}, {0.09f, 0.09f, 0.10f}, {0.10f, 0.22f, 0.70f}};
            static const Col ML[11] = {{0.76f, 0.58f, 0.34f}, {0.70f, 0.70f, 0.73f}, {0.96f, 0.96f, 0.98f}, {1.00f, 0.94f, 0.55f},
                                      {0.70f, 0.99f, 0.99f}, {1.00f, 0.78f, 0.30f}, {0.74f, 1.00f, 0.68f}, {0.94f, 0.98f, 1.00f}, {1.00f, 0.55f, 0.58f}, {0.24f, 0.24f, 0.26f}, {0.36f, 0.54f, 1.00f}};  // 9 = Schatten (ab 1.53 schwarz/dunkelgrau wie die Schattenrüstung), 10 = Azurit: königsblau
            static const Col WD{0.30f, 0.20f, 0.10f}, WM{0.50f, 0.35f, 0.18f}, WL{0.64f, 0.47f, 0.25f};  // Holzstiel
            static const Col OUT{0.07f, 0.07f, 0.08f};
            // Stiel = Diagonale von links unten (bei den Werkzeugen); beim Schwert Griff und Knauf links unten
            auto isHandle = [](int kind, int r, int c) {
                if (kind == 3) return r >= 12 && c <= 4;
                return r + c >= 13 && r + c <= 16 && r >= 6 && c <= 8;
            };
            auto paint = [&](int idx, const char* const* T, int kind, int mat) {
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const char ch = T[y][x];
                        if (ch == '.') continue;
                        Col c = OUT;
                        if (ch != 'K') {
                            const int lv = ch - '0';  // 1..4
                            if (isHandle(kind, y, x) && mat == 9) c = lv <= 2 ? Col{0.05f, 0.05f, 0.055f} : Col{0.16f, 0.16f, 0.17f};  // Schatten: auch der Stiel schwarz
                            else if (isHandle(kind, y, x)) c = lv <= 1 ? WD : (lv == 2 ? WM : (lv == 3 ? WM : WL));
                            else c = lv == 1 ? scale(MD[mat], 0.8f) : (lv == 2 ? MD[mat] : (lv == 3 ? MM[mat] : ML[mat]));
                        }
                        setPx(idx, x, y, c);
                    }
            };
            // Werkzeug-Stufen: 0 Holz, 1 Stein, 2 Eisen, 3 Diamant, 4 Feueropal, 5 Glasit, 6 Frostium -> Materialindex
            static const int TOOLMAT[8] = {0, 1, 2, 4, 5, 6, 7, 8};  // 7 = Rubin
            for (int cls = 0; cls < 3; ++cls)
                for (int tier = 0; tier < 8; ++tier) {
                    const int idx = tier < 4 ? 5 + cls * 4 + tier : (tier == 4 ? 18 + cls : (tier == 5 ? 38 + cls : (tier == 6 ? 46 + cls : 68 + cls)));
                    paint(idx, cls == 0 ? PICK : (cls == 1 ? AXE : SHOVEL), cls, TOOLMAT[tier]);
                }
            for (int tier = 0; tier < 8; ++tier) paint(49 + tier, SWORD, 3, tier);  // Schwerter 49..56 (52 = früheres Goldschwert)
            paint(71, SWORD, 3, 8);                                                 // Rubinschwert
            paint(93, PICK, 0, 10); paint(94, AXE, 1, 10); paint(95, SHOVEL, 2, 10);   // Azuritwerkzeuge (ab 1.52)
            paint(96, SWORD, 3, 10);
            paint(101, PICK, 0, 9); paint(102, AXE, 1, 9); paint(103, SHOVEL, 2, 9);  // Schattenwerkzeuge (ab 1.52)
            paint(104, SWORD, 3, 9);
        }
        {   // Fleisch (62-65) und Giftflasche (66)
            static const char* MEAT[16] = {
                "................", "................", "................", ".....KKKKK......", "....KRRRRRK.....", "...KRRFRRRRK....",
                "..KRRRFFRRRRK...", "..KRRRRFRRRRRK..", "..KRRRRRFFRRRK..", "...KRRRRRRFRRK..", "....KRRRRRRRK...", ".....KKRRRRKK...",
                ".......KKKK.....", "................", "................", "................"};
            const Col RAW[2] = {{0.80f, 0.25f, 0.25f}, {0.95f, 0.85f, 0.80f}}, COOK[2] = {{0.55f, 0.32f, 0.15f}, {0.78f, 0.58f, 0.32f}};
            const Col PRAW[2] = {{0.88f, 0.45f, 0.45f}, {0.96f, 0.90f, 0.86f}}, PCOOK[2] = {{0.70f, 0.45f, 0.20f}, {0.88f, 0.70f, 0.40f}};
            const Col* P[4] = {RAW, COOK, PRAW, PCOOK};
            for (int k = 0; k < 4; ++k)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const char ch = MEAT[y][x];
                        if (ch == '.') continue;
                        Col c = ch == 'K' ? scale(P[k][0], 0.45f) : (ch == 'F' ? P[k][1] : scale(P[k][0], 0.92f + 0.16f * rnd01(x, y, 9500 + k)));
                        setPx(62 + k, x, y, c);
                    }
            static const char* BOT[16] = {
                "................", "......KKKK......", "......KccK......", ".......KK.......", "......KGGK......", ".....KGggGK.....",
                "....KGgggggK....", "....KGgggggK....", "....KGgggggK....", "....KGggggGK....", "....KGGgggGK....", ".....KGGGGK.....",
                "......KKKK......", "................", "................", "................"};
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const char ch = BOT[y][x];
                    if (ch == '.') continue;
                    Col c = ch == 'K' ? Col{0.10f, 0.14f, 0.10f} : ch == 'c' ? Col{0.55f, 0.40f, 0.25f} : ch == 'G' ? Col{0.70f, 0.85f, 0.75f} : Col{0.25f, 0.80f, 0.20f};
                    if (ch == 'g' && x == 6 && y == 6) c = Col{0.70f, 1.f, 0.60f};  // Glanz
                    setPx(66, x, y, c);
                }
        }
        {   // Holztür (61), ab 1.39/1.40 wie die gesetzte Tür: Vorderseite (16x32) auf 8x16 verkleinert, Eisenbeschlag bleibt dunkel
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 8; ++x) {
                    float r = 0, g = 0, b = 0;
                    int dark = -1, darkSum = 1 << 30;
                    for (int k = 0; k < 4; ++k) {
                        const uint8_t* q = itemtex::DOOR_FRONT + ((y * 2 + k / 2) * 16 + x * 2 + k % 2) * 3;
                        r += q[0]; g += q[1]; b += q[2];
                        const int sum = q[0] + q[1] + q[2];
                        if (sum < darkSum) { darkSum = sum; dark = k; }
                    }
                    Col c{r / 1020.f, g / 1020.f, b / 1020.f};
                    if (darkSum < 200) {  // Griff
                        const uint8_t* q = itemtex::DOOR_FRONT + ((y * 2 + dark / 2) * 16 + x * 2 + dark % 2) * 3;
                        c = Col{q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
                    }
                    setPx(61, x + 4, y, c);
                }
        }

    // Rüstung (Symbole 21..32): je Material Helm, Brustpanzer, Hose, Stiefel; Umriss aus einer Pixelmaske, Licht links oben
    {
        static const char* MASK[4][16] = {
            {"................", "................", "................", ".....######.....", "...##########...", "..############..",
             "..############..", "..############..", "..###......###..", "..###......###..", "..##........##..", "................",
             "................", "................", "................", "................"},
            {"................", "..####....####..", ".#####....#####.", ".##############.", ".##############.", "..############..",
             "...##########...", "...##########...", "...##########...", "...##########...", "...##########...", "...##########...",
             "...##########...", "....########....", "................", "................"},
            {"................", "................", "...##########...", "...##########...", "...##########...", "...####..####...",
             "...####..####...", "...####..####...", "...####..####...", "...####..####...", "...####..####...", "...####..####...",
             "...####..####...", "...####..####...", "................", "................"},
            {"................", "................", "................", "................", "................", "................",
             "................", "..####....####..", "..####....####..", "..####....####..", "..####....####..", ".#####...#####..",
             ".#####...######.", ".#####...######.", "................", "................"}};
        static const Col AM[8] = {{0.80f, 0.80f, 0.83f}, {0.35f, 0.92f, 0.92f}, {0.92f, 0.40f, 0.07f} /* ab 1.89 Feueropal */, {0.50f, 0.90f, 0.44f}, {0.74f, 0.90f, 1.00f},
                                  {0.07f, 0.07f, 0.08f}, {0.80f, 0.12f, 0.18f}, {0.12f, 0.26f, 0.80f}};  // Schatten: schwarz, Rubin: rot, Azurit: königsblau
        static const Col AD[8] = {{0.50f, 0.50f, 0.55f}, {0.14f, 0.64f, 0.70f}, {0.56f, 0.10f, 0.04f}, {0.22f, 0.55f, 0.20f}, {0.36f, 0.58f, 0.86f},
                                  {0.02f, 0.02f, 0.02f}, {0.44f, 0.03f, 0.08f}, {0.04f, 0.08f, 0.38f}};
        for (int tier = 0; tier < 8; ++tier)
            for (int slot = 0; slot < 4; ++slot) {
                const int idx = (tier < 4 ? 21 + tier * 4 : (tier == 4 ? 41 : (tier == 5 ? 57 : (tier == 6 ? 72 : 97)))) + slot;  // Frostium hinter Glasit, Schatten, Rubin ganz hinten
                auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < 16 && y < 16 && MASK[slot][y][x] == '#'; };
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        if (!in(x, y)) continue;
                        Col c = AM[tier];
                        if (!in(x - 1, y) || !in(x, y - 1)) c = tier == 5 ? Col{0.20f, 0.20f, 0.22f} : scale(c, 1.15f);  // Lichtkante (Schatten: schwacher Glanz)
                        else if (!in(x + 1, y) || !in(x, y + 1)) c = AD[tier];         // Schattenkante
                        setPx(idx, x * TILE_PX / 16, y * TILE_PX / 16, c);
                    }
            }
    }
    }

    // ab 1.60: einheitlicher Boden. Erdblock, Erdteil aller Grasseiten und der verbrannten Erde und alle Unterseiten sind
    // dieselbe Erde; Gras (grün, Rubin, Azur, gelb) und Asche haben dasselbe Muster wie das normale Gras, nur ihre eigene Farbe.
    {
        auto P = [&](int t, int x, int y) { return &px[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x) * 4]; };
        auto lum = [](const uint8_t* p) { return 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2]; };
        auto mean = [&](int t, float m[3]) {
            m[0] = m[1] = m[2] = 0;
            for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) { const uint8_t* q = P(t, x, y); for (int k = 0; k < 3; ++k) m[k] += q[k]; }
            for (int k = 0; k < 3; ++k) m[k] /= float(TILE_PX * TILE_PX);
        };
        float mg[3], mr[3], ma[3], ms[3], my[3] = {172.f, 152.f, 78.f};  // Farben der bisherigen Oberseiten, Gelb wie in der Vorschau
        mean(TILE_GRASS_TOP, mg); mean(TILE_RUBY_GRASS_TOP, mr); mean(TILE_AZURE_GRASS_TOP, ma); mean(TILE_ASH, ms);
        const float lg = 0.299f * mg[0] + 0.587f * mg[1] + 0.114f * mg[2];
        std::vector<uint8_t> top(NPX * 4), side(NPX * 4), dirt(NPX * 4);
        for (int i = 0; i < NPX; ++i) {
            const int x = i % TILE_PX, y = i / TILE_PX;
            std::copy(P(TILE_GRASS_TOP, x, y), P(TILE_GRASS_TOP, x, y) + 4, &top[size_t(i) * 4]);
            std::copy(P(TILE_GRASS_SIDE, x, y), P(TILE_GRASS_SIDE, x, y) + 4, &side[size_t(i) * 4]);
            std::copy(P(TILE_DIRT, x, y), P(TILE_DIRT, x, y) + 4, &dirt[size_t(i) * 4]);
        }
        struct Var { int topT, sideT; const float* m; } vs[5] = {{TILE_GRASS_TOP, TILE_GRASS_SIDE, mg}, {TILE_RUBY_GRASS_TOP, TILE_RUBY_GRASS_SIDE, mr},
            {TILE_AZURE_GRASS_TOP, TILE_AZURE_GRASS_SIDE, ma}, {TILE_ASH, TILE_BURNT_SIDE, ms}, {TILE_YELLOW_GRASS_TOP, TILE_YELLOW_GRASS_SIDE, my}};
        for (int v = 0; v < 5; ++v)
            for (int i = 0; i < NPX; ++i) {
                const int x = i % TILE_PX, y = i / TILE_PX;
                const uint8_t* gt = &top[size_t(i) * 4];
                uint8_t* dt = P(vs[v].topT, x, y);
                const float k = lum(gt) / lg;
                for (int c = 0; c < 3; ++c) dt[c] = v == 0 ? gt[c] : uint8_t(std::min(255.f, vs[v].m[c] * k));
                dt[3] = 255;
                const uint8_t* gs = &side[size_t(i) * 4];
                uint8_t* ds = P(vs[v].sideT, x, y);
                if (gs[1] > gs[0] * 0.9f) {  // Grasüberhang (auch die dunklen Halme)
                    const float ks = lum(gs) / lg;
                    for (int c = 0; c < 3; ++c) ds[c] = v == 0 ? gs[c] : uint8_t(std::min(255.f, vs[v].m[c] * ks));
                } else for (int c = 0; c < 3; ++c) ds[c] = gs[c];  // ab 2.34 aus der Seite selbst (mit dem Schatten unter dem Gras)
                ds[3] = 255;
            }
        // ab 1.62: Wildgras in den Farben von Gras, Rubin-, Azur- und gelbem Gras (Helligkeit aus der grauen Vorlage)
        {
            const float* cols[4] = {mg, mr, ma, my};
            for (int c = 0; c < 4; ++c)
                for (int v = 0; v < 12; ++v)
                    for (int y = 0; y < TILE_PX; ++y)
                        for (int x = 0; x < TILE_PX; ++x) {
                            const uint8_t* q = itemtex3::WILD_GRASS_TEX[v] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                            uint8_t* d = P(TILE_WG0 + c * 12 + v, x, y);
                            if (q[3] < 128) { d[0] = d[1] = d[2] = 0; d[3] = 0; continue; }
                            const float k = 0.55f + 0.85f * (q[0] / 255.f);  // grau 0..1 -> dunkler bis heller als das Gras
                            for (int i = 0; i < 3; ++i) d[i] = uint8_t(std::min(255.f, cols[c][i] * k));
                            d[3] = 255;
                        }
            // Wildgrassamen (Symbol 114): die Grassamen (89) blasser, olivgrün
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = P(TILE_ITEM0 + 89, x, y);
                    uint8_t* d = P(TILE_ITEM0 + 114, x, y);
                    d[3] = q[3];
                    if (q[1] > q[0] * 1.05f) { const float l = lum(q) / 255.f; d[0] = uint8_t(std::min(255.f, (0.30f + 0.70f * l) * 255.f)); d[1] = uint8_t(std::min(255.f, (0.32f + 0.75f * l) * 255.f)); d[2] = uint8_t((0.12f + 0.35f * l) * 255.f); }
                    else { d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; }
                }
        }
        // gelbe Grassamen (Symbol 107): die normalen Grassamen (89) in Gelb
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* q = P(TILE_ITEM0 + 89, x, y);
                uint8_t* d = P(TILE_ITEM0 + 107, x, y);
                d[3] = q[3];
                if (q[1] > q[0] * 1.05f) { const float l = lum(q) / 255.f; d[0] = uint8_t(std::min(255.f, (0.25f + 0.95f * l) * 255.f)); d[1] = uint8_t(std::min(255.f, (0.20f + 0.78f * l) * 255.f)); d[2] = uint8_t((0.03f + 0.15f * l) * 255.f); }
                else { d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; }
            }
    }

    // ab 1.61: Goldadler und Heißluftballon (RGBA, Alpha für Flügelfransen, Laterne und Sandsäcke)
    {
        const uint8_t* SRC[19] = {itemtex2::EG_BODY_TEX, itemtex2::EG_CHEST_TEX, itemtex2::EG_HEADF_TEX, itemtex2::EG_HEADS_TEX, itemtex2::EG_HEADT_TEX,
                                  itemtex2::EG_WING_TEX, itemtex2::EG_TAIL_TEX, itemtex2::EG_BEAK_TEX, itemtex2::EG_FOOT_TEX, itemtex2::EG_BIB_TEX,
                                  itemtex2::BL_CLOTH_TEX, itemtex2::BL_CAP_TEX, itemtex2::BL_FLOOR_TEX, itemtex2::BL_SIDE_TEX, itemtex2::BL_ROPE_TEX,
                                  itemtex2::BL_POST_TEX, itemtex2::BL_CRATE_TEX, itemtex2::BL_LANTERN_TEX, itemtex2::BL_BAG_TEX};
        for (int k = 0; k < 19; ++k)
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const int t = TILE_EG_BODY + k;
                    const uint8_t* q = SRC[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                    uint8_t* d = &px[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x) * 4];
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3] >= 128 ? 255 : 0;
                }
    }
    {   // ab 1.63: Geleeblock (Alpha bleibt: halbdurchsichtig im Wasser-Durchgang) und Quallengelee (Symbol 115), nach den Vorlagen
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const int t = TILE_JELLY;
                uint8_t* d = &px[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x) * 4];
                const uint8_t* q = itemtex3::JELLY_BLOCK_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3];
                const int ti = TILE_ITEM0 + 115;
                uint8_t* e = &px[(size_t((ti / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (ti % ATLAS_N) * TILE_PX + x) * 4];
                const uint8_t* r = itemtex3::JELLY_GOO_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                e[0] = r[0]; e[1] = r[1]; e[2] = r[2]; e[3] = r[3] >= 128 ? 255 : 0;
                const int tc = TILE_ITEM0 + 116;  // ab 1.66: Kletterkrallen
                uint8_t* f = &px[(size_t((tc / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tc % ATLAS_N) * TILE_PX + x) * 4];
                const uint8_t* q2 = itemtex3::CLIMB_CLAWS_TEX + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                f[0] = q2[0]; f[1] = q2[1]; f[2] = q2[2]; f[3] = q2[3] >= 128 ? 255 : 0;
            }
    }
    {   // ab 1.67: Voltarit (117), Kerne (118-120), Voltaritrüstung (121-124), Stäbe (125-127), Leuchtstab (128), Blitzkette (129),
        // Voltariterz (130, Blockkachel). Voltarit, Rüstung und Erz sind die Azurit-Bilder in Gold umgefärbt.
        auto T = [&](int tile, int x, int y) { return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4]; };
        auto gold = [](const uint8_t* s, uint8_t* d, bool onlyBlue) {
            d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
            if (s[3] == 0 || (onlyBlue && int(s[2]) <= int(s[0]) + 25)) return;
            const float l = 0.30f * s[0] + 0.59f * s[1] + 0.11f * s[2];
            const float t = std::max(0.f, std::min(1.f, (l - 15.f) / 95.f));  // dunkles Gold -> helles Gelb
            d[0] = uint8_t(150.f + 105.f * t); d[1] = uint8_t(96.f + 144.f * t); d[2] = uint8_t(8.f + 70.f * t);
        };
        const int I0 = TILE_ITEM0;
        const uint8_t* TX[7] = {itemtex3::FIRE_CORE_TEX, itemtex3::FROST_CORE_TEX, itemtex3::BOLT_CORE_TEX,
                                itemtex3::FIRE_WAND_TEX, itemtex3::FROST_WAND_TEX, itemtex3::BOLT_WAND_TEX, itemtex3::GLOWSTICK_TEX};
        const int TI[7] = {118, 119, 120, 125, 126, 127, 128};
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                gold(T(I0 + 92, x, y), T(I0 + 117, x, y), false);                                  // Voltarit
                for (int k = 0; k < 4; ++k) gold(T(I0 + 97 + k, x, y), T(I0 + 121 + k, x, y), false);  // Rüstung
                gold(T(TILE_AZURITE_ORE, x, y), T(I0 + 130, x, y), true);                            // Erz: nur die Kristalle
                for (int k = 0; k < 4; ++k) gold(T(I0 + 93 + k, x, y), T(I0 + 140 + k, x, y), true);    // Werkzeuge: nur der Kopf (Stiel bleibt Holz)
                for (int k = 0; k < 7; ++k) {
                    const uint8_t* q = TX[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                    uint8_t* d = T(I0 + TI[k], x, y);
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3] >= 128 ? 255 : 0;
                }
                // Blitzkette: Kette der Kreuzkette (88), das goldene Kreuz weg, dafür ein kleiner gelber Blitz
                const uint8_t* c = T(I0 + 88, x, y);
                uint8_t* d = T(I0 + 129, x, y);
                const bool cross = c[3] > 0 && c[1] > 140;
                d[0] = c[0]; d[1] = c[1]; d[2] = c[2]; d[3] = cross ? 0 : c[3];
            }
        // 131-139: Stoff der Rüstungen fürs Spielermodell (je Stufe 0-8 aus den Farben des Brustpanzer-Bilds: Platten mit Fugen)
        static const int CHEST_ICON[9] = {22, 26, 30, 34, 42, 58, 73, 98, 122};
        for (int tier = 0; tier < 9; ++tier) {
            std::vector<std::array<int, 4>> cols;  // Leuchtkraft, r, g, b
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = T(I0 + CHEST_ICON[tier], x, y);
                    if (q[3] > 127) cols.push_back({q[0] * 3 + q[1] * 6 + q[2], q[0], q[1], q[2]});
                }
            if (cols.empty()) continue;
            std::sort(cols.begin(), cols.end());
            const auto& dk = cols[cols.size() / 6];
            const auto& md = cols[cols.size() / 2];
            const auto& lt = cols[cols.size() * 6 / 7];
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const int py = y * 16 / TILE_PX, pxl = x * 16 / TILE_PX;
                    const auto& c = (py % 5 == 4 || (pxl % 8 == 7 && py % 10 < 5)) ? dk : (py % 5 == 0 ? lt : md);
                    uint8_t* d = T(I0 + 131 + tier, x, y);
                    d[0] = uint8_t(c[1]); d[1] = uint8_t(c[2]); d[2] = uint8_t(c[3]); d[3] = 255;
                }
        }
        {   // ab 1.68: neue Rüstungsbilder (das Eisen-Vorlage) für alle neun Materialien, Kohle und Glasit neu.
            // Jedes Material bekommt die Farben seines bisherigen Brustpanzer-Bilds (dunkel / mittel / hell) als Verlauf über die
            // Helligkeit der grauen Vorlage; die Umrisslinie wird zum dunkelsten Ton.
            static const int CH[9] = {22, 26, 30, 34, 42, 58, 73, 98, 122};       // Brustpanzer je Stufe (Farbquelle)
            static const int FIRST[9] = {21, 25, 29, 33, 41, 57, 72, 97, 121};    // Helm je Stufe, danach Brust, Hose, Stiefel
            const uint8_t* SRC[4] = {itemtex4::ARMOR_HELM_TEX, itemtex4::ARMOR_CHEST_TEX, itemtex4::ARMOR_LEGS_TEX, itemtex4::ARMOR_BOOTS_TEX};
            auto lum = [](float r, float g, float b) { return 0.30f * r + 0.59f * g + 0.11f * b; };
            float pal[9][3][3];
            for (int tier = 0; tier < 9; ++tier) {  // erst alle Farben holen (bevor die Bilder überschrieben werden)
                std::vector<std::array<float, 4>> c;
                for (int y = 0; y < TILE_PX; ++y)
                    for (int x = 0; x < TILE_PX; ++x) {
                        const uint8_t* q = T(I0 + CH[tier], x, y);
                        if (q[3] > 127) c.push_back({lum(q[0], q[1], q[2]), float(q[0]), float(q[1]), float(q[2])});
                    }
                std::sort(c.begin(), c.end());
                if (c.empty()) c.push_back({128.f, 128.f, 128.f, 128.f});
                const size_t idx[3] = {c.size() / 8, c.size() / 2, c.size() * 9 / 10};
                for (int k = 0; k < 3; ++k) for (int ch = 0; ch < 3; ++ch) pal[tier][k][ch] = c[idx[k]][1 + ch];
                const float* dk = pal[tier][0]; const float* lt = pal[tier][2];
                if (lum(lt[0], lt[1], lt[2]) - lum(dk[0], dk[1], dk[2]) < 70.f) {  // fast einfarbig (Schatten): Kontrast herstellen
                    float base[3] = {pal[tier][1][0], pal[tier][1][1], pal[tier][1][2]};
                    for (int ch = 0; ch < 3; ++ch) {
                        const float l2 = std::min(255.f, base[ch] + 70.f);
                        pal[tier][0][ch] = base[ch] * 0.55f;
                        pal[tier][1][ch] = base[ch] * 0.6f + l2 * 0.4f - (l2 - base[ch]) * 0.2f;
                        pal[tier][2][ch] = l2;
                    }
                }
            }
            for (int tier = 0; tier < 9; ++tier)
                for (int k = 0; k < 4; ++k)
                    for (int y = 0; y < TILE_PX; ++y)
                        for (int x = 0; x < TILE_PX; ++x) {
                            const uint8_t* q = SRC[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                            uint8_t* d = T(I0 + FIRST[tier] + k, x, y);
                            if (q[3] < 128) { d[0] = d[1] = d[2] = d[3] = 0; continue; }
                            d[3] = 255;
                            if (tier == 0) { d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; continue; }  // Eisen: die Vorlage selbst
                            const float L = lum(q[0], q[1], q[2]);
                            const float* dk = pal[tier][0]; const float* md = pal[tier][1]; const float* lt = pal[tier][2];
                            for (int ch = 0; ch < 3; ++ch) {
                                float v;
                                if (L < 75.f) v = dk[ch] * 0.4f;  // Umriss
                                else {
                                    const float t = std::max(0.f, std::min(1.f, (L - 85.f) / 140.f));
                                    if (t < 0.45f) v = dk[ch] + (md[ch] - dk[ch]) * (t / 0.45f);
                                    else if (t < 0.85f) v = md[ch] + (lt[ch] - md[ch]) * ((t - 0.45f) / 0.4f);
                                    else v = lt[ch] + (std::min(255.f, lt[ch] * 1.18f + 25.f) - lt[ch]) * ((t - 0.85f) / 0.15f);
                                }
                                d[ch] = uint8_t(std::max(0.f, std::min(255.f, v)));
                            }
                        }
            const uint8_t* NEWI[2] = {itemtex4::COAL_TEX, itemtex4::GLASIT_TEX};
            const int NEWT[2] = {1, 37};  // Kohle, Glasit
            for (int k = 0; k < 2; ++k)
                for (int y = 0; y < TILE_PX; ++y)
                    for (int x = 0; x < TILE_PX; ++x) {
                        const uint8_t* q = NEWI[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                        uint8_t* d = T(I0 + NEWT[k], x, y);
                        d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3] >= 128 ? 255 : 0;
                    }
        }
        static const char* BOLT[7] = {"...##", "..##.", ".##..", "#####", "..##.", ".##..", ".#..."};
        for (int j = 0; j < 7; ++j)
            for (int i = 0; i < 5; ++i)
                if (BOLT[j][i] == '#') {
                    uint8_t* d = T(I0 + 129, (5 + i) * TILE_PX / 16, (9 + j) * TILE_PX / 16);
                    const bool edge = i == 0 || j == 3;
                    d[0] = 255; d[1] = uint8_t(edge ? 190 : 228); d[2] = uint8_t(edge ? 20 : 60); d[3] = 255;
                }
    }

    for (int k = 0; k < 36; ++k)  // ab 1.61: Spielermodell nach der Texturvorlage
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const int t = TILE_PL0 + k;
                const uint8_t* q = playertex::PL_TILES[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                uint8_t* d = &px[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x) * 4];
                d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
            }

    {   // ab 1.62: Qualle (der Vorlage) und Blut
        const uint8_t* SRC[4] = {itemtex3::JF_TOP_TEX, itemtex3::JF_SIDE_TEX, itemtex3::JF_BOTTOM_TEX, itemtex3::JF_TENT_TEX};
        for (int k = 0; k < 5; ++k)
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const int t = TILE_JF_TOP + k;
                    uint8_t* d = &px[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x) * 4];
                    if (k == 4) { const float n = rnd01(x, y, 6262); d[0] = uint8_t(150 + 60 * n); d[1] = uint8_t(10 + 15 * n); d[2] = uint8_t(12 + 12 * n); d[3] = 255; continue; }
                    const uint8_t* q = SRC[k] + ((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX) * 4;
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3] >= 128 ? 255 : 0;
                }
    }

    // Risse fürs Abbauen (10 Stufen, ab 1.53 wieder die alten): Strahlen vom Zentrum, die mit dem Fortschritt länger und dicker werden
    {
        struct Pt { int x, y, st; };
        std::vector<Pt> pts;
        const float step = 0.6f * TILE_PX / 16.f;
        for (int k = 0; k < 9; ++k) {
            float a = (k + rnd01(k, 1, 777) * 0.8f) * 6.2831853f / 9.f;
            float fx = TILE_PX * 0.5f, fy = TILE_PX * 0.5f;
            for (int st = 0; st < 20; ++st) {
                a += (rnd01(k, st + 5, 778) - 0.5f) * 0.9f;  // Knicke im Riss
                fx += std::cos(a) * step;
                fy += std::sin(a) * step;
                int ix = int(fx), iy = int(fy);
                if (ix < 0 || iy < 0 || ix >= TILE_PX || iy >= TILE_PX) break;
                pts.push_back({ix, iy, st});
            }
        }
        for (int stage = 0; stage < 10; ++stage) {
            std::vector<char> mark(NPX, 0);
            int reach = 1 + stage * 2, thick = (stage - 4) * 3;
            for (auto& p : pts) {
                if (p.st > reach) continue;
                mark[p.y * TILE_PX + p.x] = 1;
                if (stage >= 5 && p.st <= thick) {  // ab Stufe 5 werden die Risse dicker
                    static const int nb[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                    for (auto& d : nb) {
                        int nx = p.x + d[0], ny = p.y + d[1];
                        if (nx >= 0 && ny >= 0 && nx < TILE_PX && ny < TILE_PX && rnd01(nx, ny, 779) > 0.45f) mark[ny * TILE_PX + nx] = 1;
                    }
                }
            }
            int tile = TILE_CRACK0 + stage;
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    int ax = (tile % ATLAS_N) * TILE_PX + x, ay = (tile / ATLAS_N) * TILE_PX + y;
                    uint8_t* p = &px[(size_t(ay) * ATLAS_PX + ax) * 4];
                    bool m = mark[y * TILE_PX + x];
                    p[0] = p[1] = p[2] = m ? 10 : 0;
                    p[3] = m ? 255 : 0;  // Alpha 0 = durchsichtig (wird beim Zeichnen verworfen)
                }
        }
    }
}

static_assert(TILE_LX_TIP - TILE_SC_TOP + 1 == mobtex::COUNT, "Tierkacheln passen nicht zu mobtex");

// ---------- ab 1.69: Erdöl, Sägetisch, Möbel, Eimer ----------
// Die Kacheln liegen hinter den Gegenstandsbildern (TILE_ITEM0 + 150 ...). Eimer sind Gegenstandsbilder 144-147.
constexpr int TILE_X169 = TILE_ITEM0 + 150;
constexpr int TILE_OIL = TILE_X169, TILE_SAW_TOP = TILE_X169 + 1, TILE_SAW_SIDE = TILE_X169 + 2, TILE_SAW_BLADE = TILE_X169 + 3,
              TILE_METAL = TILE_X169 + 4, TILE_CUSHION = TILE_X169 + 5, TILE_DRAWER0 = TILE_X169 + 6, TILE_FURN_ICON0 = TILE_X169 + 12,
              TILE_SAW_ICON = TILE_X169 + 48, TILE_STONE_BRICKS = TILE_X169 + 49;  // ab 1.70 Steinziegel
// ab 1.71 Holztüren in den anderen fünf Holzarten: je 10 Kacheln (Reihenfolge DOOR_KINDS), dazu je ein Symbol
constexpr int TILE_DOOR_W0 = TILE_X169 + 50, TILE_DOOR_ICON0 = TILE_X169 + 100, TILE_DOOR_ICON_OAK = TILE_ITEM0 + 61;
inline const int* doorKinds() {
    static const int K[10] = {TILE_DOOR_LOWER, TILE_DOOR_UPPER, TILE_DOOR_BACK_L, TILE_DOOR_BACK_U, TILE_DOOR_LATCH_L, TILE_DOOR_LATCH_U,
                              TILE_DOOR_HINGE_L, TILE_DOOR_HINGE_U, TILE_DOOR_TOP, TILE_DOOR_BOTTOM};
    return K;
}
// Kachel einer Türseite in Holzart wood (0 = Eiche: die alte Kachel)
inline int rwDoorTile0();  // ab 1.90 Rostholz (eigene Kacheln, weiter hinten im Atlas)
inline int newDoorTile0();  // ab 1.94 Glas, Buntglas, Kunststoff (16..44, Kacheln ganz hinten)
inline int doorTileWood(int tile, int wood) {
    const bool nw = wood >= 16 && wood < 45;
    if (!nw && (wood <= 0 || wood > 6)) return tile;
    const int* K = doorKinds();
    for (int k = 0; k < 10; ++k) if (K[k] == tile) return nw ? newDoorTile0() + (wood - 16) * 10 + k : wood == 6 ? rwDoorTile0() + k : TILE_DOOR_W0 + (wood - 1) * 10 + k;
    return tile;
}
static_assert(TILE_DOOR_ICON0 + 4 < ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.72 Wetterteilchen: Regen (Strich), Schneeflocke (Kreuz), Ascheflocke, Sandstreifen
constexpr int TILE_WX_RAIN = TILE_X169 + 105, TILE_WX_SNOW = TILE_X169 + 106, TILE_WX_ASH = TILE_X169 + 107, TILE_WX_SAND = TILE_X169 + 108;
static_assert(TILE_WX_SAND < ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.72 Schnee-Erde (Seite: Grasblock mit weißem statt grünem Rand), Schneeziegel, Schneeball
constexpr int TILE_SNOW_SIDE = TILE_X169 + 109, TILE_SNOW_BRICKS = TILE_X169 + 110, TILE_SNOWBALL = TILE_X169 + 111;
// ab 1.72 Mumie: 12 Kacheln wie beim Gruftschreiter (Teile oben links in der Kachel, 16 Pixel je Block)
constexpr int TILE_MM_HEAD_F = TILE_X169 + 112, TILE_MM_HEAD_S = TILE_X169 + 113, TILE_MM_HEAD_B = TILE_X169 + 114, TILE_MM_HEAD_T = TILE_X169 + 115,
              TILE_MM_BODY_F = TILE_X169 + 116, TILE_MM_BODY_B = TILE_X169 + 117, TILE_MM_ARM_F = TILE_X169 + 118, TILE_MM_ARM_S = TILE_X169 + 119,
              TILE_MM_ARM_B = TILE_X169 + 120, TILE_MM_LEG_F = TILE_X169 + 121, TILE_MM_LEG_S = TILE_X169 + 122, TILE_MM_LEG_B = TILE_X169 + 123;
static_assert(TILE_MM_LEG_B < ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.73 Troll und Yeti: je 12 Kacheln in der Reihenfolge der Mumie (SKN_*)
enum : int { SKN_HEAD_F, SKN_HEAD_S, SKN_HEAD_B, SKN_HEAD_T, SKN_BODY_F, SKN_BODY_B, SKN_ARM_F, SKN_ARM_S, SKN_ARM_B, SKN_LEG_F, SKN_LEG_S, SKN_LEG_B, SKN_COUNT };
constexpr int TILE_TR0 = TILE_X169 + 124, TILE_YT0 = TILE_X169 + 136;
// ab 1.73 Kunststoff in 14 Farben: Block (Möbel, Treppen, Stufen), Granulat (Symbol), Schubladen-Front der Kommode,
// Polymerisator (6 Seiten, Vorderseite auch in Betrieb) und die Möbel-Symbole (Art * 14 + Farbe)
constexpr int PLASTIC_COLORS = 14;
constexpr int TILE_PLASTIC0 = TILE_X169 + 148, TILE_GRANULATE0 = TILE_X169 + 162, TILE_PDRAWER0 = TILE_X169 + 176;
constexpr int TILE_POLY_FRONT = TILE_X169 + 190, TILE_POLY_LIT = TILE_X169 + 191, TILE_POLY_BACK = TILE_X169 + 192, TILE_POLY_LEFT = TILE_X169 + 193,
              TILE_POLY_RIGHT = TILE_X169 + 194, TILE_POLY_TOP = TILE_X169 + 195, TILE_POLY_BOTTOM = TILE_X169 + 196;
constexpr int TILE_PFURN_ICON0 = TILE_X169 + 197;
static_assert(TILE_PFURN_ICON0 + 6 * PLASTIC_COLORS - 1 < ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.74 Kunststofflampen (14), Kunststoffscheiben (14, halbdurchsichtig) und ihre Symbole (14)
constexpr int TILE_PLAMP0 = TILE_PFURN_ICON0 + 6 * PLASTIC_COLORS, TILE_PPANE0 = TILE_PLAMP0 + PLASTIC_COLORS, TILE_PPANE_ICON0 = TILE_PPANE0 + PLASTIC_COLORS;
constexpr int TILE_CAVE0 = TILE_PPANE_ICON0 + PLASTIC_COLORS;  // ab 1.75 Höhlen-Update (14 Kacheln; bis 1.74 Phantomlampen)
constexpr int TILE_RAFT_SAIL = TILE_CAVE0 + PLASTIC_COLORS, TILE_RAFT_ICON0 = TILE_RAFT_SAIL + 1;  // ab 1.74 Floß: Segel, Symbole je Holzart (6)
static_assert(TILE_RAFT_ICON0 + 5 < ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.75 Höhlen-Update (Spinnenhöhle, Pilzhöhle): Symbole der Höhlenfunde (Seide, Herz, Spinnenkette, violette Grassamen, Pilz),
// Spinne und Königin (Körper, Kopf, Bein), Spinnwebe, Eiersack, Ranke, violettes Gras (oben, Seite), hohes violettes Gras (12 Formen),
// Großpilz (Stiel, Schnittfläche, Hut, leuchtende Unterseite) und der kleine Leuchtpilz
constexpr int TILE_C175 = TILE_RAFT_ICON0 + 6;
constexpr int TILE_XI0 = TILE_C175;  // + Sorte - 1
constexpr int TILE_SPIDER_BODY = TILE_C175 + 5, TILE_SPIDER_HEAD = TILE_C175 + 6, TILE_SPIDER_LEG = TILE_C175 + 7;
constexpr int TILE_QUEEN_BODY = TILE_C175 + 8, TILE_QUEEN_HEAD = TILE_C175 + 9, TILE_QUEEN_LEG = TILE_C175 + 10;
constexpr int TILE_COBWEB = TILE_C175 + 11, TILE_EGGSAC = TILE_C175 + 12, TILE_VVINE = TILE_C175 + 13;
constexpr int TILE_VGRASS_TOP = TILE_C175 + 14, TILE_VGRASS_SIDE = TILE_C175 + 15, TILE_VWG0 = TILE_C175 + 16;
constexpr int TILE_MSTEM = TILE_C175 + 28, TILE_MSTEM_TOP = TILE_C175 + 29, TILE_MCAP = TILE_C175 + 30, TILE_MCAP_UNDER = TILE_C175 + 31;
constexpr int TILE_MUSHROOM = TILE_C175 + 32, TILE_C175_END = TILE_C175 + 33;
static_assert(TILE_C175_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.76 Zerkleinerer (Vorderseite, Vorderseite in Betrieb, rechts, hinten, links, oben, unten) und Buntglas: je Farbe die
// 16 Rahmen-Varianten des Glases (wie TILE_PANE0, Bit 1 links, 2 rechts, 4 oben, 8 unten: dort Rahmen), eingefärbt
constexpr int TILE_CRUSH_FRONT = TILE_C175_END, TILE_CRUSH_LIT = TILE_CRUSH_FRONT + 1, TILE_CRUSH_RIGHT = TILE_CRUSH_FRONT + 2,
              TILE_CRUSH_BACK = TILE_CRUSH_FRONT + 3, TILE_CRUSH_LEFT = TILE_CRUSH_FRONT + 4, TILE_CRUSH_TOP = TILE_CRUSH_FRONT + 5,
              TILE_CRUSH_BOTTOM = TILE_CRUSH_FRONT + 6;
constexpr int TILE_DGLASS0 = TILE_CRUSH_FRONT + 7;  // + Farbe * 16 + Variante
constexpr int TILE_C176_END = TILE_DGLASS0 + 16 * 14;
static_assert(TILE_C176_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.77 Spinnen nach der Vorlage: Oberseite des Hinterleibs mit hellem Kreuz (Spinne, Königin), Kieferklauen
constexpr int TILE_SPIDER_TOP = TILE_C176_END, TILE_QUEEN_TOP = TILE_C176_END + 1, TILE_SPIDER_FANG = TILE_C176_END + 2;
constexpr int TILE_C177_END = TILE_C176_END + 3;
static_assert(TILE_C177_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.78 Gemüse: je Sorte 5 Kacheln (Gemüse, Samen, Spross, junge Pflanze, reife Pflanze), danach die Gemüsesuppe
constexpr int TILE_VEG0 = TILE_C177_END, TILE_SOUP = TILE_VEG0 + 25, TILE_C178_END = TILE_SOUP + 1;
static_assert(TILE_C178_END <= ATLAS_N * ATLAS_N, "Atlas voll");
constexpr int TILE_SHADOW = TILE_C178_END, TILE_BUTTERFLY0 = TILE_SHADOW + 1 /* 3 Farben */, TILE_FIREFLY = TILE_BUTTERFLY0 + 3, TILE_BIRD = TILE_FIREFLY + 1,
              TILE_SPORE = TILE_BIRD + 1, TILE_C179_END = TILE_SPORE + 1;  // ab 1.79 weicher runder Schatten, Schmetterlingsflügel, Glühwürmchen, Vogelflügel
static_assert(TILE_C179_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.80 Gießkanne, nasse Erde (gegossen oder beregnet), Wasserfall (Seiten fließenden Wassers) und fließende Oberfläche
constexpr int TILE_CAN = TILE_C179_END, TILE_WET_DIRT = TILE_CAN + 1, TILE_WATER_FALL = TILE_CAN + 2, TILE_WATER_FLOW = TILE_CAN + 3,
              TILE_C180_END = TILE_CAN + 4;
static_assert(TILE_C180_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.81 Schwefeltiefe
constexpr int TILE_BASALT = TILE_C180_END, TILE_BASALT_CRUST = TILE_BASALT + 1, TILE_BASALT_BRICKS = TILE_BASALT + 2,
              TILE_SULFUR_MIST = TILE_BASALT + 3, TILE_SUD = TILE_BASALT + 4, TILE_SUD_FALL = TILE_BASALT + 5, TILE_SUD_FLOW = TILE_BASALT + 6,
              TILE_SULFUR_CRYSTAL = TILE_BASALT + 7, TILE_SUD_BUCKET = TILE_BASALT + 8, TILE_MIST_ORB = TILE_BASALT + 9,
              TILE_WALKER0 = TILE_BASALT + 10,  // Basaltkoloss: 10 Kacheln (Kopf, Rumpf, Arm, Bein je vorn/Seite, Schulter)
              TILE_EYE0 = TILE_WALKER0 + 10,    // Glimmauge: Kern vorn (Auge), Kern Seite, Scherbe
              TILE_MIST_PUFF = TILE_EYE0 + 3,   // Nebelschwade über dem Sud (weich, halbdurchsichtig)
              TILE_BLEACH_SALT = TILE_EYE0 + 4,  // Bleichsalz
              TILE_C181_END = TILE_EYE0 + 5;
static_assert(TILE_C181_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.82 Schwefelblock, Schwefelziegel, Schwefelfackel (das Symbol ist die Fackel selbst)
constexpr int TILE_SULFUR_BLOCK = TILE_C181_END, TILE_SULFUR_BRICKS = TILE_SULFUR_BLOCK + 1, TILE_SULFUR_TORCH = TILE_SULFUR_BLOCK + 2,
              TILE_SULFUR_TORCH_ICON = TILE_SULFUR_TORCH, TILE_C182_END = TILE_SULFUR_BLOCK + 3;
static_assert(TILE_C182_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.84 Grillen und Libellen (flache Flächen wie die Schmetterlinge)
constexpr int TILE_CRICKET = TILE_C182_END, TILE_DFLY_BODY = TILE_CRICKET + 1, TILE_DFLY_WING = TILE_CRICKET + 2, TILE_C184_END = TILE_CRICKET + 3;
static_assert(TILE_C184_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.85 Salzkrabbe: die acht Krabbenkacheln in Salzweiß (Panzer oben, vorn, Stielauge, Schere, Arm, Bein, Seite, unten)
constexpr int TILE_SALC_TOP = TILE_C184_END, TILE_SALC_FRONT = TILE_SALC_TOP + 1, TILE_SALC_EYE = TILE_SALC_TOP + 2, TILE_SALC_CLAW = TILE_SALC_TOP + 3,
              TILE_SALC_ARM = TILE_SALC_TOP + 4, TILE_SALC_LEG = TILE_SALC_TOP + 5, TILE_SALC_SIDE = TILE_SALC_TOP + 6, TILE_SALC_UNDER = TILE_SALC_TOP + 7,
              TILE_ENCH0 = TILE_SALC_TOP + 8,  // ab 1.85 schimmernder Rüstungsstoff: je Stufe 4 Bilder (wandernder Glanzstreifen)
              TILE_C185_END = TILE_ENCH0 + 9 * 4;
static_assert(TILE_C185_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.87 Metallgitter (Eisenstäbe mit Lücken, auch das Symbol)
constexpr int TILE_BARS = TILE_C185_END, TILE_SULFUR_CORE = TILE_BARS + 1, TILE_SULFUR_WAND = TILE_BARS + 2, TILE_BARS_SIDE = TILE_BARS + 3, TILE_C187_END = TILE_BARS + 4;  // ab 1.88 Seiten der Gitterstäbe  // ab 1.87 auch Schwefelkern und Schwefelstab
static_assert(TILE_C187_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.89 Rosthain: Rostholz (Stamm Seite/oben, Laub, Bretter, Setzling), Gras (oben, Seite), Wildgras (12 Formen), Fuchs (9 Teile)
constexpr int TILE_RUST_LOG_SIDE = TILE_C187_END, TILE_RUST_LOG_TOP = TILE_C187_END + 1, TILE_RUST_LEAVES = TILE_C187_END + 2,
              TILE_RUST_PLANKS = TILE_C187_END + 3, TILE_RUST_SAPLING = TILE_C187_END + 4, TILE_RUST_GRASS_TOP = TILE_C187_END + 5,
              TILE_RUST_GRASS_SIDE = TILE_C187_END + 6, TILE_RUST_WG0 = TILE_C187_END + 7, TILE_RFX0 = TILE_RUST_WG0 + 12,
              TILE_SULFUR_NECKLACE = TILE_RFX0 + 9 /* Schwefelkette */, TILE_C189_END = TILE_SULFUR_NECKLACE + 1;
static_assert(TILE_C189_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.90: Rostgrassamen, Walfett, Rostholz für Möbel (Schubladen-Front, 6 Symbole), Tür (10 Seiten, Symbol) und Floß (Symbol), Orca (orcatex)
constexpr int TILE_RUST_GRASS_SEED = TILE_C189_END, TILE_WHALE_FAT = TILE_C189_END + 1, TILE_RW_DRAWER = TILE_C189_END + 2,
              TILE_RW_FURN_ICON0 = TILE_C189_END + 3, TILE_RW_DOOR0 = TILE_RW_FURN_ICON0 + 6, TILE_RW_DOOR_ICON = TILE_RW_DOOR0 + 10,
              TILE_RW_RAFT_ICON = TILE_RW_DOOR_ICON + 1, TILE_ORCA0 = TILE_RW_RAFT_ICON + 1, TILE_C190_END = TILE_ORCA0 + 22;
// ab 1.91: ganz durchsichtige Kachel (schmale Flächen von Flossen, die sonst als dunkle Linien um die Form zu sehen waren)
constexpr int TILE_CLEAR = TILE_C190_END, TILE_C191_END = TILE_CLEAR + 1;
static_assert(TILE_C191_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.93: Symbole der Glastreppen und -stufen (je Glas und 14 Buntglasfarben)
constexpr int TILE_GSHAPE_ICON0 = TILE_C191_END, TILE_C193_END = TILE_GSHAPE_ICON0 + 30;
static_assert(TILE_C193_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.94: Fische der Schwärme im Ozean (3 Arten, flach), Glas- und Kunststofftüren: Material der Tür im Zustand (wie die Holzart):
// 16 Glas, 17..30 Buntglas (Farbe 0..13), 31..44 Kunststoff (Farbe 0..13); je 10 Kacheln wie die Holztür, dann je ein Symbol
constexpr int DOOR_MAT_GLASS = 16, DOOR_MAT_DGLASS0 = 17, DOOR_MAT_PLASTIC0 = 31, DOOR_MAT_END = 45, DOOR_MATS_NEW = DOOR_MAT_END - DOOR_MAT_GLASS;
inline bool doorMatNew(int m) { return m >= DOOR_MAT_GLASS && m < DOOR_MAT_END; }
inline bool doorMatGlass(int m) { return m >= DOOR_MAT_GLASS && m < DOOR_MAT_PLASTIC0; }
inline bool doorMatDyedGlass(int m) { return m >= DOOR_MAT_DGLASS0 && m < DOOR_MAT_PLASTIC0; }
inline bool doorMatPlastic(int m) { return m >= DOOR_MAT_PLASTIC0 && m < DOOR_MAT_END; }
constexpr int TILE_FISH0 = TILE_C193_END, TILE_DOOR_M0 = TILE_FISH0 + 3, TILE_DOOR_MICON0 = TILE_DOOR_M0 + DOOR_MATS_NEW * 10,
              TILE_C194_END = TILE_DOOR_MICON0 + DOOR_MATS_NEW;
static_assert(TILE_C194_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 1.95 Accessoires: je ein Symbol (Reihenfolge wie AccKind ab 1); Platz für spätere bis 32
// ab 1.95 dazu Flieger aus Flächen wie Schmetterling und Libelle: Fledermaus des Schwefelbruchs und Möwe, je Flügel und Körper
constexpr int TILE_ACC0 = TILE_C194_END, TILE_BAT0 = TILE_ACC0 + 32, TILE_GULL0 = TILE_BAT0 + 2, TILE_C195_END = TILE_GULL0 + 2;
static_assert(TILE_C195_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 2.03 Mehrspieler: Hautkacheln der Mitspieler (je 36 wie TILE_PL0)
constexpr int MP_SKIN_SLOTS = 7;
constexpr int TILE_MP_SKIN0 = TILE_C195_END, TILE_C203_END = TILE_MP_SKIN0 + MP_SKIN_SLOTS * 36;
static_assert(TILE_C203_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 2.06: Schneefuchs (9 Kacheln wie TILE_FX_FACE..TILE_FX_TIP); ab 2.09 Silberschlüssel (auf dem Platz des entfernten Dietrichs)
constexpr int TILE_SILVER_KEY = TILE_C203_END, TILE_SFX0 = TILE_SILVER_KEY + 1, TILE_C206_END = TILE_SFX0 + 9;
// ab 2.07: Laub ohne Löcher für den Leistungsmodus HOCH (7 Kacheln in der Reihenfolge von LEAF_TILES)
constexpr int TILE_SLEAF0 = TILE_C206_END, TILE_C207_END = TILE_SLEAF0 + 7;
static_assert(TILE_C207_END <= ATLAS_N * ATLAS_N, "Atlas voll");
// ab 2.33 Rhodochrosit und seine Ziegel
constexpr int TILE_RHODO = TILE_C207_END, TILE_RHODO_BRICKS = TILE_RHODO + 1, TILE_C233_END = TILE_RHODO_BRICKS + 1;
// ab 2.34 Rhodochrosit in der Welt: 4 x 4 Ausschnitte eines zusammenhängenden Bildes (TILE_RHODO bleibt für Symbole und Splitter)
constexpr int TILE_RHODO_W0 = TILE_C233_END;
// ab 2.34 Stein der Menüwand (das Bild, das der Stein in der Welt bis 2.33 hatte)
constexpr int TILE_WALL_STONE = TILE_RHODO_W0 + 16, TILE_C234_END = TILE_WALL_STONE + 1;
// ab 2.33 Laub in der Ferne: Zu jeder Laubkachel t liegt dieselbe ohne Löcher (wie TILE_SLEAF0..) auf t + LEAF_SOLID_OFF, genau
// einen halben Atlas tiefer. Ferne Chunks zeichnen ihr Laub damit ganz deckend, ohne neue Ecken (WORLD_VS, u_leafSolid).
constexpr int LEAF_SOLID_OFF = ATLAS_N * ATLAS_N / 2;
// ab 2.36 Bodenbilder über 8 x 8 Blöcke (Textures236.h), je Bodenart 64 Kacheln; im freien Teil der unteren Hälfte, hinter dem fernen Laub
constexpr int GROUND_MATS = 10, GROUND_WET = 9, TILE_GROUND0 = 53 * ATLAS_N;
inline constexpr int GROUND_T[GROUND_MATS] = {TILE_STONE, TILE_DIRT, TILE_SAND, TILE_GRASS_TOP, TILE_RUBY_GRASS_TOP, TILE_AZURE_GRASS_TOP, TILE_YELLOW_GRASS_TOP, TILE_RUST_GRASS_TOP, TILE_VGRASS_TOP, TILE_WET_DIRT};
static_assert(TILE_GROUND0 + GROUND_MATS * 64 <= ATLAS_N * ATLAS_N - 1 && TILE_GROUND0 > TILE_RUST_LEAVES + LEAF_SOLID_OFF, "Bodenbilder: Platz im Atlas");
static_assert(TILE_C234_END <= LEAF_SOLID_OFF, "Atlas voll (die untere Hälfte gehört dem fernen Laub)");
static_assert(TILE_C206_END <= ATLAS_N * ATLAS_N, "Atlas voll");
static_assert(TILE_C190_END <= ATLAS_N * ATLAS_N, "Atlas voll");
inline int rwDoorTile0() { return TILE_RW_DOOR0; }
inline int newDoorTile0() { return TILE_DOOR_M0; }
// Kacheln je Holzart (ab 1.90 mit Rostholz auf eigenen Plätzen)
inline int drawerTile(int wood) { return wood == 6 ? TILE_RW_DRAWER : TILE_DRAWER0 + std::max(0, std::min(5, wood)); }
inline int furnIconTile(int kind, int wood) { return wood == 6 ? TILE_RW_FURN_ICON0 + kind : TILE_FURN_ICON0 + kind * 6 + std::max(0, std::min(5, wood)); }
inline int doorIconTile(int wood) { return doorMatNew(wood) ? TILE_DOOR_MICON0 + wood - DOOR_MAT_GLASS : wood == 6 ? TILE_RW_DOOR_ICON : wood >= 1 && wood <= 5 ? TILE_DOOR_ICON0 + wood - 1 : TILE_DOOR_ICON_OAK; }
inline int raftIconTile(int wood) { return wood == 6 ? TILE_RW_RAFT_ICON : TILE_RAFT_ICON0 + std::max(0, std::min(5, wood)); }
// Farben des Kunststoffs (0 Naturweiß, 1 Schwarz, 2 Rot, 3 Zitronengelb, 4 Grün, 5 Blau, 6 Türkis, 7 Pink, 8 Hellblau, 9 Hellgrün,
// 10 Mint, 11 Orange, 12 Violett, 13 Magenta)
inline const uint8_t* plasticRGB(int c) {
    static const uint8_t C[PLASTIC_COLORS][3] = {{242, 239, 230}, {34, 34, 40}, {228, 48, 60}, {255, 217, 58}, {53, 181, 74}, {47, 99, 224}, {31, 196, 196},
                                                 {255, 133, 192}, {140, 205, 255}, {166, 234, 106}, {143, 232, 196}, {255, 138, 30}, {138, 74, 216}, {216, 50, 158}};
    return C[c < 0 || c >= PLASTIC_COLORS ? 0 : c];
}
// ab 1.74 Lichtfarbe der Kunststofflampen (heller als der Kunststoff selbst; Schwarz leuchtet als Schwarzlicht violett)
// i = 0..13 Kunststofflampe, 14..27 Phantomlampe: beide leuchten in der Farbe ihres Kunststoffs (hellste Komponente = 1);
// die schwarze Lampe als violettes Schwarzlicht (schwarzes Licht wäre keins)
inline void lampLightRGB(int i, float out[3]) {
    if (i == 14) { out[0] = 0.78f; out[1] = 0.58f; out[2] = 1.0f; return; }  // ab 1.75 Leuchtpilze und Großpilze: weiches Violett
    if (i == 15) { out[0] = 0.62f; out[1] = 1.0f; out[2] = 0.22f; return; }  // ab 1.81 Schwefelsud und Schwefelloch: Gelbgrün
    if (i == 16) { out[0] = 0.70f; out[1] = 1.0f; out[2] = 0.32f; return; }  // ab 1.81 Schwefelkristall: Hellgrün
    const int c = i >= 14 ? i - 14 : i;
    if (c == 1) { out[0] = 0.55f; out[1] = 0.30f; out[2] = 1.0f; return; }
    const uint8_t* p = plasticRGB(c);
    for (int k = 0; k < 3; ++k) out[k] = 0.08f + 0.92f * p[k] / 255.f;
    const float mx = std::max(out[0], std::max(out[1], out[2]));
    for (int k = 0; k < 3; ++k) out[k] /= mx;
}
#include "ItemTextures5.h"
#include "MummyTextures.h"
#include "SkinTextures.h"
#include "PolymerTextures.h"
inline void makeAtlasExtras169(std::vector<uint8_t>& px) {
    using namespace atlas_detail;
    auto T = [&](int tile, int x, int y) { return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4]; };
    auto put = [&](int tile, int x, int y, int r, int g, int b, int a = 255) {
        uint8_t* d = T(tile, x, y);
        d[0] = uint8_t(std::max(0, std::min(255, r))); d[1] = uint8_t(std::max(0, std::min(255, g))); d[2] = uint8_t(std::max(0, std::min(255, b))); d[3] = uint8_t(a);
    };
    auto clearTile = [&](int tile) { for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) put(tile, x, y, 0, 0, 0, 0); };
    // Eimer (die Bilder)
    const uint8_t* BK[4] = {itemtex5::BUCKET_EMPTY_TEX, itemtex5::BUCKET_WATER_TEX, itemtex5::BUCKET_LAVA_TEX, itemtex5::BUCKET_OIL_TEX};
    for (int k = 0; k < 4; ++k)
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) { const uint8_t* q = BK[k] + (y * 16 + x) * 4; put(TILE_ITEM0 + 144 + k, x, y, q[0], q[1], q[2], q[3] >= 128 ? 255 : 0); }
    // Erdöl: fast schwarz mit bläulich-violettem Schimmer
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float n = rnd01(x, y, 1691), sh = std::sin(float(x + y * 2) * 0.55f) * 0.5f + 0.5f;
            const int b = int(10 + n * 8 + sh * 10);
            put(TILE_OIL, x, y, b + int(sh * 6), b, b + 6 + int(sh * 14));
        }
    // Sägetisch: Platte (helles Holz, Schlitz in der Mitte), Seite (dunkler Rahmen, helle Füllung, Nieten), Sägeblatt, Metall
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float n = rnd01(x, y, 1692);
            int r = 212 + int(n * 18) - (y % 4 == 3 ? 28 : 0), g = 146 + int(n * 14) - (y % 4 == 3 ? 24 : 0), b = 72 + int(n * 10) - (y % 4 == 3 ? 14 : 0);
            if ((x == 7 || x == 8) && y >= 2 && y <= 13) { r = 46; g = 30; b = 18; }  // Schlitz für das Blatt
            put(TILE_SAW_TOP, x, y, r, g, b);
            // Seite
            const bool frame = x <= 1 || x >= 14 || y <= 1 || y >= 14;
            const bool inner = x >= 3 && x <= 12 && y >= 3 && y <= 12;
            const bool edge = (x == 2 || x == 13 || y == 2 || y == 13) && !frame;
            if (frame) { r = 104 + int(n * 14); g = 64 + int(n * 10); b = 34 + int(n * 8); if ((x + y * 3) % 7 == 0) { r -= 12; g -= 8; b -= 5; } }
            else if (edge) { r = 70; g = 42; b = 22; }
            else { r = 196 + int(n * 16) - ((x % 3 == 0) ? 22 : 0); g = 128 + int(n * 12) - ((x % 3 == 0) ? 16 : 0); b = 62 + int(n * 8) - ((x % 3 == 0) ? 10 : 0); }
            (void)inner;
            const bool rivet = ((x == 4 || x == 11) && (y == 4 || y == 11)) || ((x == 0 || x == 15) && y == 0);
            if (rivet) { r = 92; g = 92; b = 98; }
            put(TILE_SAW_SIDE, x, y, r, g, b);
            // Metall
            const int m = 128 + int(n * 18) + (y <= 1 ? 30 : 0) - (y >= 14 ? 30 : 0);
            put(TILE_METAL, x, y, m, m, m + 6);
        }
    clearTile(TILE_SAW_BLADE);  // gerades, rundes Sägeblatt (obere Hälfte sichtbar), mit Zähnen
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float dx = float(x) + 0.5f - 8.f, dy = float(y) + 0.5f - 16.f, r = std::sqrt(dx * dx + dy * dy);
            const float ang = std::atan2(dy, dx);
            const bool tooth = std::fmod(ang * 9.f / 3.14159f + 20.f, 2.f) < 1.f;
            if (r > 8.f || (r > 7.f && !tooth)) continue;
            int c = 226 - int(r * 4.f);
            if (r < 2.5f) c = 120;                       // Nabe
            if (r > 6.9f) c = 200;                       // Zähne
            if (std::fabs(r - 5.f) < 0.5f) c -= 25;      // Ring
            put(TILE_SAW_BLADE, x, y, c, c, c + 4);
        }
    // Polster: helles, leicht gemustertes Weiß
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float n = rnd01(x, y, 1693);
            int c = 226 + int(n * 14) - ((x + y) % 5 == 0 ? 10 : 0);
            if (x == 0 || y == 0 || x == 15 || y == 15) c -= 26;
            put(TILE_CUSHION, x, y, c, c, c - 3);
        }
    // Holzfarben je Holzart (aus den Brettern): dunkel, mittel, hell
    static const int PLANK_T[6] = {TILE_PLANKS, TILE_RUBY_PLANKS, TILE_PALM_PLANKS, TILE_SPRUCE_PLANKS, TILE_AZURE_PLANKS, TILE_GOLD_PLANKS};
    for (int w = 0; w < 6; ++w) {
        std::vector<std::array<int, 4>> cols;
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) { const uint8_t* q = T(PLANK_T[w], x, y); cols.push_back({q[0] * 3 + q[1] * 6 + q[2], q[0], q[1], q[2]}); }
        std::sort(cols.begin(), cols.end());
        const auto& dk = cols[cols.size() / 10];
        const auto& md = cols[cols.size() / 2];
        const auto& lt = cols[cols.size() * 9 / 10];
        // Schubladen-Front: Bretter-Bild mit dunklem Rahmen, 2 x 2 Schubladen und Griffen
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint8_t* q = T(PLANK_T[w], x, y);
                int r = q[0], g = q[1], b = q[2];
                // ab 1.70 je Block eine Spalte mit zwei Schubladen (die Kommode ist zwei Blöcke breit, zusammen 2 x 2 wie das Symbol)
                const bool line = x == 0 || x == 15 || y == 0 || y == 15 || y == 7 || y == 8;
                const bool handle = (y == 3 || y == 4 || y == 11 || y == 12) && x >= 6 && x <= 9;
                if (line) { r = dk[1] * 6 / 10; g = dk[2] * 6 / 10; b = dk[3] * 6 / 10; }
                else if (handle) { r = 30; g = 24; b = 20; }
                else if (y == 1 || y == 9) { r = std::min(255, r + 18); g = std::min(255, g + 14); b = std::min(255, b + 10); }
                put(TILE_DRAWER0 + w, x, y, r, g, b);
            }
        // Bilder der Möbel (Vorderansicht, Holzfarben)
        static const char* ICON[6][16] = {
            {"................", "...DD......DD...", "...DLD....DLD...", "...DLDDDDDDLD...", "...DLLLLLLLLD...", "...DLDDDDDDLD...", "...DLLLLLLLLD...", "...DLDDDDDDLD...",
             "..DDDDDDDDDDDD..", "..DLLLLLLLLLLD..", "..DMMMMMMMMMMD..", "..DDDDDDDDDDDD..", "...DMD....DMD...", "...DMD....DMD...", "...DMD....DMD...", "...DDD....DDD..."},
            {"................", "................", "................", "DDDDDDDDDDDDDDDD", "DLLLLLLLLLLLLLLD", "DMMMMMMMMMMMMMMD", "DDDDDDDDDDDDDDDD", ".DMD........DMD.",
             ".DMD........DMD.", ".DMD........DMD.", ".DMD........DMD.", ".DMD........DMD.", ".DMD........DMD.", ".DMD........DMD.", ".DDD........DDD.", "................"},
            {"................", "................", "DDDDDDDDDDDDDDDD", "DLLLLLLLLLLLLLLD", "DDDDDDDDDDDDDDDD", "DMMMMMMDDMMMMMMD", "DMMMHHMDDMHHMMMD", "DMMMMMMDDMMMMMMD",
             "DDDDDDDDDDDDDDDD", "DMMMMMMDDMMMMMMD", "DMMMHHMDDMHHMMMD", "DMMMMMMDDMMMMMMD", "DDDDDDDDDDDDDDDD", "DMD..........DMD", "DDD..........DDD", "................"},
            {"................", "................", "................", "................", "................", "................", "..DDDDDDDDDDDD..", "..DLLLLLLLLLLD..",
             "..DMMMMMMMMMMD..", "..DDDDDDDDDDDD..", "...DMD....DMD...", "...DMD....DMD...", "...DMD....DMD...", "...DMD....DMD...", "...DDD....DDD...", "................"},
            {"................", "................", "................", "DDDDDDDDDDDDDDDD", "DLLLLLLLLLLLLLLD", "DMMMMMMMMMMMMMMD", "DDDDDDDDDDDDDDDD", ".DMD........DMD.",
             "DDDDDDDDDDDDDDDD", "DLLLLLLLLLLLLLLD", "DMMMMMMMMMMMMMMD", "DDDDDDDDDDDDDDDD", ".DMD........DMD.", ".DMD........DMD.", ".DMD........DMD.", ".DDD........DDD."},
            {"................", "................", "................", "..DDDDDDDDDDDD..", "..DCCCCCDCCCCD..", "DDDCCCCCDCCCCDDD", "DLDCCCCCDCCCCDLD", "DLDccccccccccDLD",
             "DLDCCCCCDCCCCDLD", "DLDCCCCCDCCCCDLD", "DLDDDDDDDDDDDDLD", "DLLLLLLLLLLLLLLD", "DMMMMMMMMMMMMMMD", "DDDDDDDDDDDDDDDD", ".DD..........DD.", "................"}};
        for (int k = 0; k < 6; ++k) {
            const int tile = TILE_FURN_ICON0 + k * 6 + w;
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const char ch = ICON[k][y][x];
                    switch (ch) {
                        case 'D': put(tile, x, y, dk[1] * 55 / 100, dk[2] * 55 / 100, dk[3] * 55 / 100); break;
                        case 'M': put(tile, x, y, md[1], md[2], md[3]); break;
                        case 'L': put(tile, x, y, lt[1], lt[2], lt[3]); break;
                        case 'H': put(tile, x, y, 28, 22, 18); break;
                        case 'C': put(tile, x, y, 232, 230, 226); break;
                        case 'c': put(tile, x, y, 196, 194, 190); break;
                        default: put(tile, x, y, 0, 0, 0, 0); break;
                    }
                }
        }
    }
    // ab 1.70 Steinziegel: aus der Steinkachel, zwei Reihen großer Ziegel, versetzt, mit Fugen und leicht abgesetzten Kanten
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint8_t* q = T(TILE_STONE, x, y);
            const int row = y / 8, ly = y % 8;
            const int jx = row == 0 ? 7 : 3;                       // senkrechte Fuge (alle 8 Pixel)
            const int lx = (x - jx - 1 + 16) % 8;                   // Lage im Ziegel 0..7 (7 = Fuge)
            int r = q[0], g = q[1], bb = q[2];
            const int avg = (r + g + bb) / 3;
            r = (r + avg) / 2 + 6; g = (g + avg) / 2 + 6; bb = (bb + avg) / 2 + 8;  // etwas heller und gleichmäßiger
            int d = 0;
            if (ly == 7 || lx == 7) d = -62;                        // Fuge
            else if (ly == 0 || lx == 0) d = 16;                    // Lichtkante oben/links
            else if (ly == 6 || lx == 6) d = -18;                   // Schattenkante unten/rechts
            put(TILE_STONE_BRICKS, x, y, r + d, g + d, bb + d);
        }
    // ab 1.71 Werkbank-Oberseite ohne 3x3-Feld (das Crafting-Gitter gibt es nicht mehr): Holzplatte mit dem Rand der Vorlage,
    // darauf ein Hammer und ein Winkel
    {
        uint8_t edge[3]; { const uint8_t* e = T(TILE_CRAFT_TOP, 0, 0); edge[0] = e[0]; edge[1] = e[1]; edge[2] = e[2]; }
        static const char* TOOLS[16] = {
            "................", "................", "...........HH...", "..........HHHH..", "...........HH...", "..........S.....",
            ".........S......", "........S.......", ".......S........", "......S.........", "................", "..W.............",
            "..W.............", "..W.............", "..WWWWWW........", "................"};
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint8_t* q = T(TILE_PLANKS, x, (y + 3) & 15);
                int r = q[0] + 8, g = q[1] + 6, b = q[2] + 4;
                if (x == 0 || x == 15 || y == 0 || y == 15) { r = edge[0]; g = edge[1]; b = edge[2]; }
                else if (x == 1 || x == 14 || y == 1 || y == 14) { r = r * 80 / 100; g = g * 80 / 100; b = b * 80 / 100; }
                switch (TOOLS[y][x]) {
                    case 'H': r = 118; g = 120; b = 128; break;   // Hammerkopf
                    case 'S': r = 92; g = 58; b = 30; break;      // Stiel
                    case 'W': r = 168; g = 172; b = 180; break;   // Winkel
                    default: break;
                }
                put(TILE_CRAFT_TOP, x, y, r, g, b);
            }
    }
    static const char* SAW[16] = {".....D.D.D......", "....DSDSDSD.....", "...DSSSSSSSD....", "..DSSSSSSSSSD...", "DDDDDDDDDDDDDDDD", "DLLLLLLLLLLLLLLD",
                                  "DDDDDDDDDDDDDDDD", "DMMMMMMMMMMMMMMD", "DMDDDDDDDDDDDDMD", "DMDLLLLLLLLLLDMD", "DMDLRLLLLLLRLDMD", "DMDLLLLLLLLLLDMD",
                                  "DMDLRLLLLLLRLDMD", "DMDDDDDDDDDDDDMD", "DMMMMMMMMMMMMMMD", "DDDDDDDDDDDDDDDD"};
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            switch (SAW[y][x]) {
                case 'D': put(TILE_SAW_ICON, x, y, 58, 34, 18); break;
                case 'M': put(TILE_SAW_ICON, x, y, 112, 70, 36); break;
                case 'L': put(TILE_SAW_ICON, x, y, 206, 140, 70); break;
                case 'S': put(TILE_SAW_ICON, x, y, 212, 212, 218); break;
                case 'R': put(TILE_SAW_ICON, x, y, 90, 90, 96); break;
                default: put(TILE_SAW_ICON, x, y, 0, 0, 0, 0); break;
            }
        }
    {   // ab 1.72 Mumie
        struct MT { int tile; const uint8_t* px; int w, h; };
        using namespace mummytex;
        const MT M[12] = {{TILE_MM_HEAD_F, HEAD_F, HEAD_F_W, HEAD_F_H}, {TILE_MM_HEAD_S, HEAD_S, HEAD_S_W, HEAD_S_H}, {TILE_MM_HEAD_B, HEAD_B, HEAD_B_W, HEAD_B_H},
                          {TILE_MM_HEAD_T, HEAD_T, HEAD_T_W, HEAD_T_H}, {TILE_MM_BODY_F, BODY_F, BODY_F_W, BODY_F_H}, {TILE_MM_BODY_B, BODY_B, BODY_B_W, BODY_B_H},
                          {TILE_MM_ARM_F, ARM_F, ARM_F_W, ARM_F_H}, {TILE_MM_ARM_S, ARM_S, ARM_S_W, ARM_S_H}, {TILE_MM_ARM_B, ARM_B, ARM_B_W, ARM_B_H},
                          {TILE_MM_LEG_F, LEG_F, LEG_F_W, LEG_F_H}, {TILE_MM_LEG_S, LEG_S, LEG_S_W, LEG_S_H}, {TILE_MM_LEG_B, LEG_B, LEG_B_W, LEG_B_H}};
        for (const MT& m : M)
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {  // außerhalb des Teils: Randpixel fortsetzen (wird nicht gezeichnet, hilft nur den Mipmaps)
                    const int sx = std::min(x, m.w - 1), sy = std::min(y, m.h - 1);
                    const uint8_t* q = m.px + (sy * m.w + sx) * 3;
                    put(m.tile, x, y, q[0], q[1], q[2]);
                }
    }
    for (int y = 0; y < 16; ++y)  // ab 1.72 Schnee-Erde, Schneeziegel, Schneeball
        for (int x = 0; x < 16; ++x) {
            const uint8_t* gs = T(TILE_GRASS_SIDE, x, y);
            const uint8_t* sn = T(TILE_SNOW, x, y);
            const bool green = int(gs[1]) > int(gs[0]) + 8 && int(gs[1]) > int(gs[2]);  // Grasanteil der Seite
            if (green) put(TILE_SNOW_SIDE, x, y, sn[0], sn[1], sn[2]); else put(TILE_SNOW_SIDE, x, y, gs[0], gs[1], gs[2]);
            const uint8_t* sb = T(TILE_STONE_BRICKS, x, y);  // Steinziegel-Muster auf Schneefarben
            const float l = (0.30f * sb[0] + 0.59f * sb[1] + 0.11f * sb[2]) / 255.f;
            const bool mortar = l < 0.42f;
            const float k = mortar ? 0.80f + 0.25f * l : 0.88f + 0.22f * (l - 0.42f);
            put(TILE_SNOW_BRICKS, x, y, int(226 * k), int(234 * k), int(246 * k));
            const float dx = x - 7.5f, dy = y - 7.5f, r = std::sqrt(dx * dx + dy * dy);
            if (r <= 6.2f) {
                const float lit = std::max(0.f, std::min(1.f, 0.55f + (-dx - dy) * 0.06f)), rim = r > 5.3f ? 0.82f : 1.f;
                const uint32_t hh = uint32_t(x * 2654435761u) ^ uint32_t(y * 40503u);
                const int nz = int(hh % 7u) - 3;
                put(TILE_SNOWBALL, x, y, int((200 + 52 * lit) * rim) + nz, int((206 + 47 * lit) * rim) + nz, int((222 + 33 * lit) * rim) + nz);
            } else put(TILE_SNOWBALL, x, y, 0, 0, 0, 0);
        }
    for (int y = 0; y < 16; ++y)  // ab 1.72 Wetterteilchen
        for (int x = 0; x < 16; ++x) {
            const uint32_t hh = uint32_t(x * 73856093) ^ uint32_t(y * 19349663);
            const int nz = int(hh % 13u) - 6;
            put(TILE_WX_RAIN, x, y, 196 + nz, 210 + nz, 232 + nz);
            const bool arm = (x >= 6 && x <= 9) || (y >= 6 && y <= 9);  // Schneeflocke: Kreuz wie ein Plus
            if (arm) put(TILE_WX_SNOW, x, y, 250, 251, 255); else put(TILE_WX_SNOW, x, y, 0, 0, 0, 0);
            const bool edge = x == 0 || y == 0 || x == 15 || y == 15;
            put(TILE_WX_ASH, x, y, (edge ? 34 : 52) + nz, (edge ? 32 : 49) + nz, (edge ? 31 : 47) + nz);
            put(TILE_WX_SAND, x, y, 238 + nz, 206 + nz, 150 + nz);  // heller als der Staub, damit die Streifen sichtbar sind
        }
    {   // ab 1.73 Troll und Yeti (Hauttexturen wie bei der Mumie)
        struct ST { const uint8_t* px; int w, h; };
        auto skin = [&](int tile0, const ST* M) {
            for (int i = 0; i < SKN_COUNT; ++i)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const int sx = std::min(x, M[i].w - 1), sy = std::min(y, M[i].h - 1);
                        const uint8_t* q = M[i].px + (sy * M[i].w + sx) * 3;
                        put(tile0 + i, x, y, q[0], q[1], q[2]);
                    }
        };
        {
            using namespace trolltex;
            const ST M[SKN_COUNT] = {{HEAD_F, 8, 8}, {HEAD_S, 8, 8}, {HEAD_B, 8, 8}, {HEAD_T, 8, 8}, {BODY_F, 8, 12}, {BODY_B, 8, 12},
                                     {ARM_F, 4, 12}, {ARM_S, 4, 12}, {ARM_B, 4, 12}, {LEG_F, 4, 12}, {LEG_S, 4, 12}, {LEG_B, 4, 12}};
            skin(TILE_TR0, M);
        }
        {
            using namespace yetitex;
            const ST M[SKN_COUNT] = {{HEAD_F, 8, 8}, {HEAD_S, 8, 8}, {HEAD_B, 8, 8}, {HEAD_T, 8, 8}, {BODY_F, 8, 12}, {BODY_B, 8, 12},
                                     {ARM_F, 4, 12}, {ARM_S, 4, 12}, {ARM_B, 4, 12}, {LEG_F, 4, 12}, {LEG_S, 4, 12}, {LEG_B, 4, 12}};
            skin(TILE_YT0, M);
        }
    }
    {   // ab 1.73 Kunststoff: glatte Fläche mit Fuge am Rand, Lichtkante oben links, Schattenkante unten rechts und kleinem Glanzpunkt
        for (int c = 0; c < PLASTIC_COLORS; ++c) {
            const uint8_t* col = plasticRGB(c);
            const float lum = (0.30f * col[0] + 0.59f * col[1] + 0.11f * col[2]) / 255.f;
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint32_t hh = uint32_t(x * 73856093) ^ uint32_t(y * 19349663) ^ uint32_t(c * 83492791);
                    const int nz = int(hh % 5u) - 2;
                    float k = 1.f; int add = nz;
                    const bool edge = x == 0 || y == 0 || x == 15 || y == 15;
                    if (edge) { k = 0.78f; add -= lum < 0.2f ? 0 : 4; }
                    else if (x == 1 || y == 1) { k = 1.07f; add += 10; }
                    else if (x == 14 || y == 14) { k = 0.88f; }
                    if (!edge && ((y == 2 && x >= 2 && x <= 4) || (x == 2 && y >= 3 && y <= 4))) { k = 1.10f; add += 26; }  // Glanzpunkt
                    put(TILE_PLASTIC0 + c, x, y, int(col[0] * k) + add, int(col[1] * k) + add, int(col[2] * k) + add);
                    // Schublade der Kommode: wie TILE_DRAWER0 (zwei Fächer mit Griff), aus Kunststoff
                    const bool line = edge || y == 7 || y == 8;
                    const bool handle = (y == 3 || y == 4 || y == 11 || y == 12) && x >= 6 && x <= 9;
                    int r = int(col[0]) + nz, g = int(col[1]) + nz, b = int(col[2]) + nz;
                    if (line) { r = r * 70 / 100; g = g * 70 / 100; b = b * 70 / 100; if (lum < 0.2f) { r += 18; g += 18; b += 18; } }
                    else if (handle) { r = 200; g = 200; b = 206; if (lum > 0.7f) { r = 120; g = 120; b = 126; } }
                    else if (y == 1 || y == 9) { r += 16; g += 16; b += 16; }
                    put(TILE_PDRAWER0 + c, x, y, r, g, b);
                }
            // Granulat: ein Häufchen Kügelchen (L hell, M mittel, D dunkel)
            static const char* PILE[16] = {
                "................", "................", "................", "................", "................", "......LM.LM.....",
                ".....LMMLMMD....", "...LM.MDLMD.LM..", "..LMMDLMMDLMMD..", "..MMDLMMDLMMDD..", ".LMMDMMDLMMDLMD.", ".MMDLMMDMMDMMDD.",
                "LMMDMMDLMMDLMMDD", "MMDDMDDMMDDMMDDD", ".DDDDDDDDDDDDDD.", "................"};
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const char ch = PILE[y][x];
                    if (ch == '.') { put(TILE_GRANULATE0 + c, x, y, 0, 0, 0, 0); continue; }
                    const float k = ch == 'L' ? 1.12f : (ch == 'M' ? 0.94f : 0.66f);
                    const int add = ch == 'L' ? 28 : (ch == 'D' && lum < 0.2f ? 22 : (ch == 'M' && lum < 0.2f ? 10 : 0));
                    put(TILE_GRANULATE0 + c, x, y, int(col[0] * k) + add, int(col[1] * k) + add, int(col[2] * k) + add);
                }
            // Möbel-Symbole: die Eichenholz-Symbole umgefärbt (Holzpixel nach ihrer Helligkeit, Polster und Griffe bleiben)
            const uint8_t* oakM = T(TILE_PLANKS, 8, 8);
            const float lo = std::max(1.f, 0.30f * oakM[0] + 0.59f * oakM[1] + 0.11f * oakM[2]);
            for (int k = 0; k < 6; ++k)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const uint8_t* q = T(TILE_FURN_ICON0 + k * 6, x, y);
                        const int dst = TILE_PFURN_ICON0 + k * PLASTIC_COLORS + c;
                        const bool wood = int(q[0]) - int(q[2]) >= 12;  // braun: Holz; grau/weiß: Polster, Griffe
                        if (q[3] == 0 || !wood) { put(dst, x, y, q[0], q[1], q[2], q[3]); continue; }
                        const float l = std::min(1.35f, (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / lo);
                        const int add = lum < 0.2f ? int(40.f * l) : 0;
                        put(dst, x, y, int(col[0] * l) + add, int(col[1] * l) + add, int(col[2] * l) + add);
                    }
        }
        // ab 1.74 Lampe, Scheibe und Scheiben-Symbol je Farbe
        for (int c = 0; c < PLASTIC_COLORS; ++c) {
            const uint8_t* col = plasticRGB(c);
            const float lum = (0.30f * col[0] + 0.59f * col[1] + 0.11f * col[2]) / 255.f;
            // Lampen: alle mit derselben Struktur, ein Kreuz aus Kunststoff teilt das Leuchtfeld in vier Felder; nur die Farbe wechselt.
            // lampMotif: 0 = Leuchtfeld, 2 = Steg aus Kunststoff
            auto lampMotif = [](int x, int y) -> int { return (x == 7 || x == 8 || y == 7 || y == 8) ? 2 : 0; };
            int glow[3];
            if (c == 1) { glow[0] = 150; glow[1] = 90; glow[2] = 255; }  // Schwarzlicht: violett
            else for (int k = 0; k < 3; ++k) glow[k] = std::min(255, int(col[k] * 0.55f + 255 * 0.45f));
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint32_t hh = uint32_t(x * 73856093) ^ uint32_t(y * 19349663) ^ uint32_t(c * 2654435761u);
                    const int nz = int(hh % 5u) - 2;
                    const bool frame = x <= 1 || y <= 1 || x >= 14 || y >= 14;
                    const int m = frame ? 2 : lampMotif(x, y);
                    if (m == 2) {  // Rahmen und Stege aus Kunststoff
                        float k = frame ? 0.80f : 0.72f; int add = nz + (lum < 0.2f ? 26 : 0);
                        if (x == 0 || y == 0) { k = 0.92f; add += 8; }        // Lichtkante
                        if (x == 15 || y == 15) k = 0.62f;                    // Schattenkante
                        put(TILE_PLAMP0 + c, x, y, int(col[0] * k) + add, int(col[1] * k) + add, int(col[2] * k) + add);
                    } else {
                        const float d = std::sqrt((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f));
                        const float k = (m == 1 ? 1.18f : 0.96f) - 0.025f * d;
                        const int hl = m == 1 ? 34 : 0;
                        put(TILE_PLAMP0 + c, x, y, int(glow[0] * k) + hl + nz, int(glow[1] * k) + hl + nz, int(glow[2] * k) + hl + nz);
                    }
                }
            // Scheibe: halbdurchsichtig in der Farbe (Alpha >= 0,5, sonst schneidet der Shader sie weg), 1 Pixel dichterer Rand,
            // zwei schräge Lichtstreifen
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const bool edge = x == 0 || y == 0 || x == 15 || y == 15;
                    const int dg = x + y;
                    const bool streak = !edge && (dg == 9 || dg == 10 || dg == 13);
                    int r = col[0], g = col[1], b = col[2], a = 132;
                    if (c == 1) { r = 60; g = 60; b = 72; a = 150; }
                    if (edge) { r = r * 72 / 100; g = g * 72 / 100; b = b * 72 / 100; a = 215; if (lum < 0.2f) { r += 30; g += 30; b += 34; } }
                    else if (streak) { r = (r + 255 * 2) / 3; g = (g + 255 * 2) / 3; b = (b + 255 * 2) / 3; a = 165; }
                    put(TILE_PPANE0 + c, x, y, r, g, b, a);
                    // Symbol: schmal wie das Glasscheiben-Symbol (10 Pixel breit), kräftiger
                    const int ix = x - 3;
                    if (ix < 0 || ix > 9) { put(TILE_PPANE_ICON0 + c, x, y, 0, 0, 0, 0); continue; }
                    const bool iedge = ix == 0 || ix == 9 || y == 0 || y == 15;
                    const bool istreak = !iedge && (ix + y == 7 || ix + y == 8 || ix + y == 12);
                    int ir = col[0], ig = col[1], ib = col[2];
                    if (iedge) { ir = ir * 70 / 100; ig = ig * 70 / 100; ib = ib * 70 / 100; if (lum < 0.2f) { ir += 40; ig += 40; ib += 46; } }
                    else if (istreak) { ir = (ir + 255) / 2; ig = (ig + 255) / 2; ib = (ib + 255) / 2; }
                    put(TILE_PPANE_ICON0 + c, x, y, ir, ig, ib, iedge ? 255 : 200);
                }
        }
        {   // ab 1.74 Floß: Segel (helles Segeltuch mit Webstruktur, zwei Nähte, Saum) und Symbole je Holzart aus den Kacheln der Welt
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) {
                    const uint32_t hh = uint32_t(x * 374761393u) ^ uint32_t(y * 668265263u);
                    const int nz = int(hh % 9u) - 4;
                    int v = 228 + nz - y / 3;                         // nach unten etwas dunkler (Schatten der Rah)
                    if ((x + y) % 4 == 0) v -= 5;                     // Webstruktur
                    if (y == 5 || y == 10) v -= 16;                   // Nähte
                    const bool hem = x == 0 || x == 15 || y == 15;
                    if (hem) v -= 24;
                    if (y == 0) v -= 34;                              // an der Rah festgebunden
                    put(TILE_RAFT_SAIL, x, y, v, v - 4, v - 12);
                }
            const int LS[6] = {TILE_WOOD_SIDE, TILE_RUBY_LOG_SIDE, TILE_PALM_SIDE, TILE_SPRUCE_SIDE, TILE_AZURE_LOG_SIDE, TILE_GOLD_LOG_SIDE};
            const int LT[6] = {TILE_WOOD_TOP, TILE_RUBY_LOG_TOP, TILE_PALM_TOP, TILE_SPRUCE_TOP, TILE_AZURE_LOG_TOP, TILE_GOLD_LOG_TOP};
            const int PK[6] = {TILE_PLANKS, TILE_RUBY_PLANKS, TILE_PALM_PLANKS, TILE_SPRUCE_PLANKS, TILE_AZURE_PLANKS, TILE_GOLD_PLANKS};
            static const char* IC[16] = {
                "........M.......", "...YYYYYYYYYY...", "....SSSSSSSSS...", "....SSSSSSSSS...", "....SSSSSSSSS...", "....SSSSSSSSS...",
                "....SSSSSSSSS...", "....SSSSSSSSS...", "....SSSSSSSSS...", "........M.......", "........M.......", "..PPPPPPPPPPPP..",
                ".PPPPPPPPPPPPPP.", "RRRRRRRRRRRRRRRR", "RRRRRRRRRRRRRRRR", ".DDDDDDDDDDDDDD."};
            for (int w = 0; w < 6; ++w)
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const char ch = IC[y][x];
                        const int dst = TILE_RAFT_ICON0 + w;
                        if (ch == '.') { put(dst, x, y, 0, 0, 0, 0); continue; }
                        const uint8_t* q = nullptr;
                        float k = 1.f;
                        if (ch == 'M' || ch == 'Y') q = T(LS[w], (x * 3) & 15, (y * 2) & 15);
                        else if (ch == 'S') { q = T(TILE_RAFT_SAIL, x, y); k = (x == 4 || y == 8) ? 0.86f : 1.f; }
                        else if (ch == 'P') { q = T(PK[w], x, (y - 11) * 4 + 2); k = y == 11 ? 1.08f : 0.95f; }
                        else if (ch == 'R') { const int lx = x % 3; q = T(LT[w], 4 + lx * 3, 5 + (y - 13) * 4); k = lx == 2 ? 0.62f : (y == 13 ? 1.05f : 0.9f); }
                        else { q = T(LS[w], x, 8); k = 0.45f; }
                        put(dst, x, y, int(q[0] * k), int(q[1] * k), int(q[2] * k));
                    }
        }
        // Polymerisator: Seiten aus der Vorlage; in Betrieb leuchten Anzeige und Lämpchen der Vorderseite heller
        const uint8_t* PS[6] = {polytex::FRONT, polytex::BACK, polytex::LEFT, polytex::RIGHT, polytex::TOP, polytex::BOTTOM};
        const int PT[6] = {TILE_POLY_FRONT, TILE_POLY_BACK, TILE_POLY_LEFT, TILE_POLY_RIGHT, TILE_POLY_TOP, TILE_POLY_BOTTOM};
        for (int i = 0; i < 6; ++i)
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x) { const uint8_t* q = PS[i] + (y * 16 + x) * 3; put(PT[i], x, y, q[0], q[1], q[2]); }
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const uint8_t* q = polytex::FRONT + (y * 16 + x) * 3;
                int r = q[0], g = q[1], b = q[2];
                if (g > r + 25 && b > r + 10) { r = r * 120 / 100; g = std::min(255, g * 150 / 100 + 20); b = std::min(255, b * 140 / 100 + 15); }  // Anzeige
                else if (r > g + 30 && r > b + 40) { r = std::min(255, r * 130 / 100 + 30); g = std::min(255, g * 125 / 100 + 15); }      // Lämpchen
                else if (y >= 11 && y <= 13 && x >= 5 && x <= 10 && r + g + b > 300) { r = std::min(255, r + 10); g = std::min(255, g + 6); }  // Granulat in der Klappe
                put(TILE_POLY_LIT, x, y, r, g, b);
            }
    }
    {   // ab 1.71 Holztüren in allen Holzarten: die Eichentür umgefärbt (Farbverhältnis der Bretter); Griff und Beschläge
        // (graue Pixel) bleiben, wie sie sind
        auto avg = [&](int tile, float out[3]) {
            double a[3] = {0, 0, 0};
            for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) { const uint8_t* q = T(tile, x, y); for (int c = 0; c < 3; ++c) a[c] += q[c]; }
            for (int c = 0; c < 3; ++c) out[c] = float(a[c] / 256.0);
        };
        const int PL[6] = {TILE_PLANKS, TILE_RUBY_PLANKS, TILE_PALM_PLANKS, TILE_SPRUCE_PLANKS, TILE_AZURE_PLANKS, TILE_GOLD_PLANKS};
        float oak[3];
        avg(PL[0], oak);
        const int* K = doorKinds();
        for (int w = 1; w < 6; ++w) {
            float tg[3];
            avg(PL[w], tg);
            // Helligkeit des Pixels relativ zur Eichenbrett-Helligkeit, Farbton der Ziel-Bretter (so bleibt z.B. Azur auch in den
            // dunklen Fugen blau statt grau)
            const float lo = 0.30f * oak[0] + 0.59f * oak[1] + 0.11f * oak[2];
            auto tint = [&](int src, int dst) {
                for (int y = 0; y < 16; ++y)
                    for (int x = 0; x < 16; ++x) {
                        const uint8_t* q = T(src, x, y);
                        const bool wood = int(q[0]) - int(q[2]) >= 14;  // braun: Holz; grau: Metall
                        if (!wood || q[3] == 0) { put(dst, x, y, q[0], q[1], q[2], q[3]); continue; }
                        const float l = (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / std::max(1.f, lo);
                        put(dst, x, y, int(tg[0] * l + 0.5f), int(tg[1] * l + 0.5f), int(tg[2] * l + 0.5f), q[3]);
                    }
            };
            for (int i = 0; i < 10; ++i) tint(K[i], TILE_DOOR_W0 + (w - 1) * 10 + i);
            tint(TILE_DOOR_ICON_OAK, TILE_DOOR_ICON0 + w - 1);
        }
    }
}
#include "Textures176.h"
#include "Textures180.h"
#include "Textures181.h"
#include "Textures182.h"
#include "Textures189.h"
#include "Textures190.h"
#include "Textures193.h"  // ab 1.93
#include "Textures194.h"  // ab 1.94
#include "Textures195.h"  // ab 1.95
#include "Textures206.h"  // ab 2.06
#include "CaveTextures.h"
