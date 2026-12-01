#pragma once
// Datengetriebene Block-Registry (ab 1.55): Name, Härte, Werkzeug und Drops der Blöcke kommen aus assets/blocks.json.
// Die eingebauten Werte (Items.h) bleiben als Rückfall: fehlt die Datei oder ist sie fehlerhaft, ändert sich nichts.
// Neue Blöcke brauchen weiterhin eine ID (Chunk.h) und eine Textur; ihre Eigenschaften stehen dann nur noch in der JSON-Datei.
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace reg {

// ---------- kleiner JSON-Leser (Objekte, Felder, Zeichenketten, Zahlen, true/false/null) ----------
struct JVal {
    enum Kind { NUL, BOOL, NUM, STR, ARR, OBJ } kind = NUL;
    bool b = false;
    double n = 0;
    std::string s;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;
    const JVal* get(const char* k) const {
        for (const auto& kv : obj) if (kv.first == k) return &kv.second;
        return nullptr;
    }
};

struct JParser {
    const char* p;
    const char* end;
    bool ok = true;
    void ws() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; }
    bool lit(const char* w) {
        const size_t n = std::strlen(w);
        if (size_t(end - p) >= n && std::strncmp(p, w, n) == 0) { p += n; return true; }
        return false;
    }
    std::string str() {
        std::string r;
        if (p >= end || *p != '"') { ok = false; return r; }
        ++p;
        while (p < end && *p != '"') {
            char c = *p++;
            if (c == '\\' && p < end) {
                const char e = *p++;
                switch (e) {
                    case 'n': r += '\n'; break;
                    case 't': r += '\t'; break;
                    case 'u':  // \uXXXX: nur ASCII übernehmen (Namen sind Großbuchstaben)
                        if (end - p >= 4) { const long v = std::strtol(std::string(p, 4).c_str(), nullptr, 16); if (v < 128) r += char(v); p += 4; }
                        break;
                    default: r += e;
                }
            } else r += c;
        }
        if (p >= end) { ok = false; return r; }
        ++p;
        return r;
    }
    JVal value(int depth = 0) {
        JVal v;
        ws();
        if (p >= end || depth > 32) { ok = false; return v; }
        if (*p == '{') {
            ++p; v.kind = JVal::OBJ; ws();
            if (p < end && *p == '}') { ++p; return v; }
            while (ok) {
                ws();
                std::string k = str();
                ws();
                if (p >= end || *p != ':') { ok = false; break; }
                ++p;
                v.obj.emplace_back(std::move(k), value(depth + 1));
                ws();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == '}') { ++p; break; }
                ok = false;
            }
        } else if (*p == '[') {
            ++p; v.kind = JVal::ARR; ws();
            if (p < end && *p == ']') { ++p; return v; }
            while (ok) {
                v.arr.push_back(value(depth + 1));
                ws();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == ']') { ++p; break; }
                ok = false;
            }
        } else if (*p == '"') {
            v.kind = JVal::STR; v.s = str();
        } else if (lit("true")) { v.kind = JVal::BOOL; v.b = true; }
        else if (lit("false")) { v.kind = JVal::BOOL; v.b = false; }
        else if (lit("null")) { v.kind = JVal::NUL; }
        else {
            char* e = nullptr;
            const std::string tmp(p, size_t(std::min<ptrdiff_t>(end - p, 64)));
            v.n = std::strtod(tmp.c_str(), &e);
            if (e == tmp.c_str()) { ok = false; return v; }
            v.kind = JVal::NUM; p += (e - tmp.c_str());
        }
        return v;
    }
};

// ---------- Registry ----------
enum : int { TOOL_NONE = -1, TOOL_PICK = 0, TOOL_AXE = 1, TOOL_SHOVEL = 2 };  // wie ToolClass in Items.h
struct BlockDef {
    bool set = false;
    std::string key, name;
    float hardness = 1.f;
    int tool = TOOL_NONE;
    bool needsTool = false;
    int minTier = 0;
    int drop = -1;  // -1 = der Block selbst, 0 = nichts, sonst ID
};

inline BlockDef* defs() { static BlockDef d[256]; return d; }
inline const BlockDef* def(uint8_t id) { const BlockDef& d = defs()[id]; return d.set ? &d : nullptr; }
inline int& loadedCount() { static int n = 0; return n; }

// Liest die Registry aus JSON-Text. Gibt die Zahl der Blöcke zurück (0 bei einem Fehler: dann bleibt alles eingebaut).
inline int loadJson(const char* text, size_t len, std::string* err = nullptr) {
    JParser ps{text, text + len};
    JVal root = ps.value();
    if (!ps.ok || root.kind != JVal::OBJ) { if (err) *err = "JSON fehlerhaft"; return 0; }
    const JVal* blocks = root.get("blocks");
    if (!blocks || blocks->kind != JVal::ARR) { if (err) *err = "kein Feld blocks"; return 0; }
    std::map<std::string, int> keys;
    if (const JVal* items = root.get("items"))
        for (const auto& kv : items->obj) if (kv.second.kind == JVal::NUM) keys[kv.first] = int(kv.second.n);
    for (const JVal& b : blocks->arr) {
        const JVal *k = b.get("key"), *id = b.get("id");
        if (k && id && k->kind == JVal::STR && id->kind == JVal::NUM) keys[k->s] = int(id->n);
    }
    BlockDef tmp[256];
    int n = 0;
    for (const JVal& b : blocks->arr) {
        const JVal* id = b.get("id");
        if (!id || id->kind != JVal::NUM || id->n < 1 || id->n > 255) { if (err) *err = "Block ohne gültige id"; return 0; }
        BlockDef d;
        d.set = true;
        if (const JVal* v = b.get("key")) d.key = v->s;
        if (const JVal* v = b.get("name")) d.name = v->s;
        if (const JVal* v = b.get("hardness")) d.hardness = float(v->n);
        if (const JVal* v = b.get("tool")) {
            d.tool = v->s == "pick" ? TOOL_PICK : v->s == "axe" ? TOOL_AXE : v->s == "shovel" ? TOOL_SHOVEL : TOOL_NONE;
        }
        if (const JVal* v = b.get("needsTool")) d.needsTool = v->b;
        if (const JVal* v = b.get("minTier")) d.minTier = int(v->n);
        if (const JVal* v = b.get("drop")) {
            if (v->kind == JVal::NUM) d.drop = int(v->n);
            else if (v->s == "NONE") d.drop = 0;
            else {
                auto it = keys.find(v->s);
                if (it == keys.end()) { if (err) *err = "unbekannter drop " + v->s; return 0; }
                d.drop = it->second;
            }
        }
        tmp[int(id->n)] = d;
        ++n;
    }
    for (int i = 0; i < 256; ++i) defs()[i] = tmp[i];
    loadedCount() = n;
    return n;
}

}  // namespace reg
