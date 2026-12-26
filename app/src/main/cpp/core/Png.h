#pragma once
// ab 2.36 PNG schreiben und lesen (für die Weltbilder), ohne fremde Bibliothek: 8 Bit je Farbe, RGB. Gelesen werden nur Dateien,
// die dieser Code selbst geschrieben hat (RGB, 8 Bit, ohne Zeilensprung).
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace png {
inline uint32_t crc(const uint8_t* p, size_t n, uint32_t c = 0) {
    static const std::array<uint32_t, 256> T = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; ++i) { uint32_t v = i; for (int k = 0; k < 8; ++k) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; t[i] = v; }
        return t;
    }();
    c = ~c;
    for (size_t i = 0; i < n; ++i) c = T[(c ^ p[i]) & 255] ^ (c >> 8);
    return ~c;
}
inline uint32_t adler(const uint8_t* p, size_t n) {
    uint32_t a = 1, b = 0;
    while (n) { const size_t k = std::min<size_t>(n, 5552); for (size_t i = 0; i < k; ++i) { a += p[i]; b += a; } a %= 65521; b %= 65521; p += k; n -= k; }
    return b << 16 | a;
}
inline constexpr uint16_t LBASE[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
inline constexpr uint8_t LEXT[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
inline constexpr uint16_t DBASE[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
inline constexpr uint8_t DEXT[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
inline constexpr uint8_t CLORD[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};

struct Bits {
    std::vector<uint8_t>& o; uint64_t b = 0; int n = 0;
    void put(uint32_t v, int k) { b |= uint64_t(v) << n; n += k; while (n >= 8) { o.push_back(uint8_t(b)); b >>= 8; n -= 8; } }
    void flush() { if (n > 0) { o.push_back(uint8_t(b)); } b = 0; n = 0; }
};
// Codelängen nach Häufigkeit, höchstens maxLen lang
inline void codeLens(const uint32_t* f, int n, int maxLen, uint8_t* len) {
    std::fill(len, len + n, uint8_t(0));
    std::vector<std::pair<uint32_t, int>> s;
    for (int i = 0; i < n; ++i) if (f[i]) s.push_back({f[i], i});
    if (s.empty()) return;
    if (s.size() == 1) { len[s[0].second] = 1; return; }
    std::sort(s.begin(), s.end());
    const int m = int(s.size());
    std::vector<uint64_t> w(size_t(2 * m)); std::vector<int> par(size_t(2 * m), 0), dep(size_t(2 * m), 0);
    for (int i = 0; i < m; ++i) w[size_t(i)] = s[size_t(i)].first;
    int a = 0, b = m, e = m;
    for (; e < 2 * m - 1; ++e) {
        int p[2];
        for (int& q : p) q = (b >= e || (a < m && w[size_t(a)] <= w[size_t(b)])) ? a++ : b++;
        w[size_t(e)] = w[size_t(p[0])] + w[size_t(p[1])]; par[size_t(p[0])] = par[size_t(p[1])] = e;
    }
    std::vector<int> cnt(size_t(maxLen) + 1, 0);
    for (int i = 2 * m - 3; i >= 0; --i) { dep[size_t(i)] = dep[size_t(par[size_t(i)])] + 1; if (i < m) ++cnt[size_t(std::min(maxLen, dep[size_t(i)]))]; }
    // zu lange Codes gekürzt: die Summe wieder auf genau 1 bringen
    long k = 0;
    for (int l = 1; l <= maxLen; ++l) k += long(cnt[size_t(l)]) << (maxLen - l);
    while (k > (1L << maxLen)) {
        --cnt[size_t(maxLen)];
        for (int l = maxLen - 1; l > 0; --l) if (cnt[size_t(l)]) { --cnt[size_t(l)]; cnt[size_t(l) + 1] += 2; break; }
        --k;
    }
    int i = 0;
    for (int l = maxLen; l > 0; --l) for (int c = 0; c < cnt[size_t(l)]; ++c) len[s[size_t(i++)].second] = uint8_t(l);
}
inline void codes(const uint8_t* len, int n, uint16_t* code) {
    int cnt[16] = {}, next[16] = {};
    for (int i = 0; i < n; ++i) ++cnt[len[i]];
    cnt[0] = 0;
    for (int l = 1, c = 0; l < 16; ++l) { c = (c + cnt[l - 1]) << 1; next[l] = c; }
    for (int i = 0; i < n; ++i) {
        if (!len[i]) continue;
        int c = next[len[i]]++, r = 0;
        for (int k = 0; k < len[i]; ++k) { r = r << 1 | (c & 1); c >>= 1; }
        code[i] = uint16_t(r);
    }
}
inline int lenSym(int l) { int s = 28; while (LBASE[s] > l) --s; return s; }
inline int distSym(int d) { int s = 29; while (DBASE[s] > d) --s; return s; }

inline void deflate(const uint8_t* in, size_t n, std::vector<uint8_t>& out) {
    Bits B{out};
    constexpr int HB = 15, CHAIN = 24;
    std::vector<int32_t> head(size_t(1) << HB, -1), prev(32768, -1);
    std::vector<uint32_t> sym;  // Zeichen oder Länge << 16 | Abstand | Kennbit
    auto hash = [&](size_t i) { return ((uint32_t(in[i]) | uint32_t(in[i + 1]) << 8 | uint32_t(in[i + 2]) << 16) * 2654435761u) >> (32 - HB); };
    static const std::array<uint8_t, 259> LS = [] { std::array<uint8_t, 259> t{}; for (int l = 3; l < 259; ++l) t[size_t(l)] = uint8_t(lenSym(l)); return t; }();
    size_t i = 0;
    do {
        sym.clear();
        uint32_t fl[286] = {}, fd[30] = {};
        while (i < n && sym.size() < 60000) {
            int best = 0, bd = 0;
            if (i + 3 <= n) {
                const uint32_t h = hash(i);
                const int lim = int(std::min<size_t>(258, n - i));
                int32_t p = head[h];
                for (int c = 0; c < CHAIN && p >= 0 && i - size_t(p) <= 32768; ++c) {
                    if (in[size_t(p) + size_t(best)] == in[i + size_t(best)] || best == 0) {
                        int l = 0;
                        while (l < lim && in[size_t(p) + size_t(l)] == in[i + size_t(l)]) ++l;
                        if (l > best) { best = l; bd = int(i - size_t(p)); if (l >= lim || l >= 128) break; }
                    }
                    const int32_t q = prev[size_t(p) & 32767];
                    if (q >= p) break;
                    p = q;
                }
            }
            const size_t step = best >= 4 || (best == 3 && bd < 4096) ? size_t(best) : 1;
            if (step > 1) { sym.push_back(0x80000000u | uint32_t(best) << 16 | uint32_t(bd - 1)); ++fl[257 + LS[size_t(best)]]; ++fd[distSym(bd)]; }
            else { sym.push_back(in[i]); ++fl[in[i]]; }
            for (size_t k = 0; k < step; ++k, ++i)
                if (i + 3 <= n) { const uint32_t h = hash(i); prev[i & 32767] = head[h]; head[h] = int32_t(i); }
        }
        fl[256] = 1;
        uint8_t ll[286], dl[30]; uint16_t lc[286] = {}, dc[30] = {};
        codeLens(fl, 286, 15, ll); codeLens(fd, 30, 15, dl);
        if (std::all_of(dl, dl + 30, [](uint8_t v) { return v == 0; })) dl[0] = 1;
        codes(ll, 286, lc); codes(dl, 30, dc);
        uint8_t all[316]; std::copy(ll, ll + 286, all); std::copy(dl, dl + 30, all + 286);
        std::vector<std::pair<uint8_t, uint8_t>> rl; uint32_t fc[19] = {};
        for (int k = 0; k < 316;) {
            int r = 1; while (k + r < 316 && all[k + r] == all[k]) ++r;
            if (all[k] == 0 && r >= 3) { const int t = std::min(r, 138); rl.push_back(t < 11 ? std::pair<uint8_t, uint8_t>{17, uint8_t(t - 3)} : std::pair<uint8_t, uint8_t>{18, uint8_t(t - 11)}); k += t; }
            else if (all[k] && r >= 4) { rl.push_back({all[k], 0}); ++k; const int t = std::min(r - 1, 6); rl.push_back({16, uint8_t(t - 3)}); k += t; }
            else { rl.push_back({all[k], 0}); ++k; }
        }
        for (auto& e : rl) ++fc[e.first];
        uint8_t cl[19]; uint16_t cc[19] = {}; codeLens(fc, 19, 7, cl); codes(cl, 19, cc);
        int hc = 19; while (hc > 4 && !cl[CLORD[hc - 1]]) --hc;
        B.put(i >= n ? 1 : 0, 1); B.put(2, 2); B.put(29, 5); B.put(29, 5); B.put(uint32_t(hc - 4), 4);
        for (int k = 0; k < hc; ++k) B.put(cl[CLORD[k]], 3);
        for (auto& e : rl) { B.put(cc[e.first], cl[e.first]); if (e.first == 16) B.put(e.second, 2); else if (e.first == 17) B.put(e.second, 3); else if (e.first == 18) B.put(e.second, 7); }
        for (uint32_t s : sym) {
            if (!(s & 0x80000000u)) { B.put(lc[s], ll[s]); continue; }
            const int l = int(s >> 16 & 0x7FFF), d = int(s & 0xFFFF) + 1, a = LS[size_t(l)], b = distSym(d);
            B.put(lc[257 + a], ll[257 + a]); B.put(uint32_t(l - LBASE[a]), LEXT[a]);
            B.put(dc[b], dl[b]); B.put(uint32_t(d - DBASE[b]), DEXT[b]);
        }
        B.put(lc[256], ll[256]);
    } while (i < n);
    B.flush();
}

struct Huff {  // Nachschlagetabelle über 15 Bit in zwei Teilen: 10 Bit direkt, längere Codes der Reihe nach
    uint16_t fast[1024]; int cnt[16]; std::vector<uint16_t> sy;
    bool build(const uint8_t* len, int n) {
        std::fill(fast, fast + 1024, uint16_t(0)); std::fill(cnt, cnt + 16, 0);
        for (int i = 0; i < n; ++i) ++cnt[len[i]];
        cnt[0] = 0;
        int offs[16] = {}; for (int l = 1; l < 16; ++l) offs[l] = offs[l - 1] + cnt[l - 1];
        sy.assign(size_t(n), 0);
        for (int i = 0; i < n; ++i) if (len[i]) sy[size_t(offs[len[i]]++)] = uint16_t(i);
        std::vector<uint16_t> c(size_t(n), 0); codes(len, n, c.data());
        for (int i = 0; i < n; ++i) if (len[i] && len[i] <= 10) for (int k = c[size_t(i)]; k < 1024; k += 1 << len[i]) fast[k] = uint16_t(i << 4 | len[i]);
        return true;
    }
};
struct Src {
    const uint8_t* p; size_t n, i = 0; uint64_t b = 0; int k = 0; bool bad = false;
    void need(int c) { while (k < c) { b |= uint64_t(i < n ? p[i] : 0) << k; if (i >= n + 8) bad = true; ++i; k += 8; } }
    uint32_t get(int c) { if (!c) return 0; need(c); const uint32_t v = uint32_t(b & ((1ull << c) - 1)); b >>= c; k -= c; return v; }
    int sym(const Huff& h) {
        need(15);
        const uint16_t f = h.fast[b & 1023];
        if (f) { b >>= f & 15; k -= f & 15; return f >> 4; }
        int code = 0, first = 0, idx = 0;
        for (int l = 1; l < 16; ++l) {
            code |= int(b >> (l - 1) & 1);
            const int c = h.cnt[l];
            if (code - first < c) { b >>= l; k -= l; return h.sy[size_t(idx + code - first)]; }
            idx += c; first = (first + c) << 1; code <<= 1;
        }
        bad = true; return 256;
    }
};
inline bool inflate(const uint8_t* in, size_t n, std::vector<uint8_t>& out, size_t want) {
    Src s{in, n};
    out.clear(); out.reserve(want);
    for (bool last = false; !last;) {
        last = s.get(1) != 0;
        if (s.get(2) != 2) return false;  // (nur die eigene Bauart)
        const int nl = int(s.get(5)) + 257, nd = int(s.get(5)) + 1, nc = int(s.get(4)) + 4;
        uint8_t cl[19] = {}, len[320] = {};
        for (int k = 0; k < nc; ++k) cl[CLORD[k]] = uint8_t(s.get(3));
        Huff hc, hl, hd; hc.build(cl, 19);
        for (int k = 0; k < nl + nd;) {
            const int c = s.sym(hc);
            if (s.bad) return false;
            if (c < 16) { len[k++] = uint8_t(c); continue; }
            int r; uint8_t v = 0;
            if (c == 16) { if (!k) return false; v = len[k - 1]; r = 3 + int(s.get(2)); } else r = c == 17 ? 3 + int(s.get(3)) : 11 + int(s.get(7));
            if (k + r > nl + nd) return false;
            while (r--) len[k++] = v;
        }
        hl.build(len, nl); hd.build(len + nl, nd);
        for (;;) {
            const int c = s.sym(hl);
            if (s.bad || out.size() > want) return false;
            if (c < 256) { out.push_back(uint8_t(c)); continue; }
            if (c == 256) break;
            if (c > 285) return false;
            const int l = LBASE[c - 257] + int(s.get(LEXT[c - 257])), ds = s.sym(hd);
            if (ds > 29) return false;
            const size_t d = DBASE[ds] + size_t(s.get(DEXT[ds]));
            if (d > out.size() || out.size() + size_t(l) > want) return false;
            for (int q = 0; q < l; ++q) out.push_back(out[out.size() - d]);
        }
    }
    return out.size() == want;
}
inline void be32(std::vector<uint8_t>& o, uint32_t v) { for (int k = 24; k >= 0; k -= 8) o.push_back(uint8_t(v >> k)); }
inline uint32_t rd32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
inline constexpr uint8_t SIG[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

inline void encode(const uint8_t* rgb, int w, int h, std::vector<uint8_t>& out) {
    const size_t row = size_t(w) * 3;
    std::vector<uint8_t> raw((row + 1) * size_t(h)), t[3];
    for (auto& v : t) v.resize(row);
    for (int y = 0; y < h; ++y) {  // je Zeile der Filter mit der kleinsten Summe (ohne, links, oben)
        const uint8_t* a = rgb + size_t(y) * row; const uint8_t* b = y ? a - row : nullptr;
        size_t sum[3] = {};
        for (size_t x = 0; x < row; ++x) {
            t[0][x] = a[x]; t[1][x] = uint8_t(a[x] - (x >= 3 ? a[x - 3] : 0)); t[2][x] = uint8_t(a[x] - (b ? b[x] : 0));
            for (int f = 0; f < 3; ++f) sum[f] += size_t(f == 0 ? t[0][x] : std::abs(int(int8_t(t[f][x]))));
        }
        const int f = int(std::min_element(sum, sum + 3) - sum);
        uint8_t* d = &raw[size_t(y) * (row + 1)];
        d[0] = uint8_t(f); std::memcpy(d + 1, t[f].data(), row);
    }
    std::vector<uint8_t> z{0x78, 0x9C};
    deflate(raw.data(), raw.size(), z);
    be32(z, adler(raw.data(), raw.size()));
    out.assign(SIG, SIG + 8);
    auto chunk = [&](const char* id, const std::vector<uint8_t>& d) {
        be32(out, uint32_t(d.size()));
        const size_t s = out.size();
        out.insert(out.end(), id, id + 4); out.insert(out.end(), d.begin(), d.end());
        be32(out, crc(&out[s], out.size() - s));
    };
    std::vector<uint8_t> hd; be32(hd, uint32_t(w)); be32(hd, uint32_t(h)); for (int v : {8, 2, 0, 0, 0}) hd.push_back(uint8_t(v));
    chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", {});
}
inline bool decode(const std::vector<uint8_t>& f, int& w, int& h, std::vector<uint8_t>& rgb) {
    if (f.size() < 45 || std::memcmp(f.data(), SIG, 8) != 0) return false;
    std::vector<uint8_t> z; w = h = 0;
    for (size_t p = 8; p + 12 <= f.size();) {
        const size_t n = rd32(&f[p]);
        if (n > f.size() - p - 12) return false;
        const uint8_t* d = &f[p + 8];
        if (!std::memcmp(&f[p + 4], "IHDR", 4) && n == 13) { w = int(rd32(d)); h = int(rd32(d + 4)); if (d[8] != 8 || d[9] != 2 || d[12] != 0) return false; }
        else if (!std::memcmp(&f[p + 4], "IDAT", 4)) z.insert(z.end(), d, d + n);
        p += n + 12;
    }
    if (w < 1 || h < 1 || w > 8192 || h > 8192 || z.size() < 6) return false;
    const size_t row = size_t(w) * 3;
    std::vector<uint8_t> raw;
    if (!inflate(&z[2], z.size() - 6, raw, (row + 1) * size_t(h))) return false;
    rgb.resize(row * size_t(h));
    for (int y = 0; y < h; ++y) {
        const uint8_t* s = &raw[size_t(y) * (row + 1)]; uint8_t* d = &rgb[size_t(y) * row]; const uint8_t* b = y ? d - row : nullptr;
        for (size_t x = 0; x < row; ++x) d[x] = uint8_t(s[x + 1] + (s[0] == 1 ? (x >= 3 ? d[x - 3] : 0) : s[0] == 2 ? (b ? b[x] : 0) : 0));
    }
    return true;
}
}  // namespace png
