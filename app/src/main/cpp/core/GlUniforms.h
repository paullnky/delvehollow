#pragma once
// ab 2.19: Uniform-Speicher. Das Spiel merkt sich je Shader-Programm, welchen Wert es zuletzt an welche Uniform geschickt hat.
//  * Ein Wert, der schon so gesetzt ist, wird nicht noch einmal an die Grafikeinheit geschickt (vorher gingen in jedem Bild
//    mehrere hundert gleiche Werte hinaus, etwa je Chunk die Einblendung 1).
//  * Die Programme ohne discard und für die ferne Landschaft bekommen ihre Werte aus diesem Speicher (glu::syncFrom) statt
//    wie bis 2.18 mit glGetUniform aus dem Welt-Programm gelesen: Lesen von der Grafikeinheit zwingt viele Treiber, erst alle
//    angestauten Befehle abzuarbeiten, und das geschah rund 200-mal je Bild.
// Wie es eingebunden ist: Am Ende dieser Datei ersetzen Makros glUseProgram, glDeleteProgram und die benutzten glUniform-Aufrufe
// durch die Funktionen hier. Der Spielcode ruft weiter glUniform... auf und muss nichts beachten, außer:
//  * neuer Grafik-Kontext (Programme neu gebaut) -> glu::reset()
//  * ein Feld (uniform vec3 x[28]) immer als Ganzes über seinen ersten Ort setzen, nie einzelne Elemente.
// Die Datei muss nach den GLES-Headern und vor dem ersten glUniform-Aufruf eingebunden werden.
#include <GLES3/gl3.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#define DVH_UNIFORM_CACHE 1

namespace glu {

struct Entry {
    std::vector<GLfloat> bits;  // zuletzt geschickter Wert, roh abgelegt (auch Ganzzahlen, 32 Bit je Zahl); leer = unbekannt
};
struct Prog {
    GLuint id = 0;
    std::vector<Entry> e;  // nach Ort
};
struct State {
    static constexpr int MAX = 24;
    Prog progs[MAX];
    Prog* cur = nullptr;
    GLuint curId = 0;
    long sent = 0, skipped = 0;  // (für Messungen)
};
inline State g_state;

constexpr int MAX_LOC = 4096;  // größere Orte (gibt es praktisch nicht) werden immer geschickt und nicht gemerkt

// neuer Grafik-Kontext: alles vergessen
inline void reset() {
    for (Prog& p : g_state.progs) { p.id = 0; p.e.clear(); }
    g_state.cur = nullptr;
    g_state.curId = 0;
}
inline Prog* find(GLuint id, bool create) {
    if (!id) return nullptr;
    Prog* free = nullptr;
    for (Prog& p : g_state.progs) {
        if (p.id == id) return &p;
        if (!p.id && !free) free = &p;
    }
    if (!create || !free) return nullptr;  // (kein Platz: dieses Programm wird nicht gemerkt, alles geht direkt hinaus)
    free->id = id;
    free->e.clear();
    return free;
}
// true = der Wert ist neu und muss geschickt werden (und ist jetzt gemerkt)
inline bool note(Prog* p, GLint loc, const void* data, size_t words) {
    if (!p || loc >= MAX_LOC) return true;
    if (size_t(loc) >= p->e.size()) p->e.resize(size_t(loc) + 1);
    std::vector<GLfloat>& b = p->e[size_t(loc)].bits;
    if (b.size() == words && std::memcmp(b.data(), data, words * 4) == 0) { ++g_state.skipped; return false; }
    b.resize(words);
    std::memcpy(b.data(), data, words * 4);
    return true;
}
inline void count() {
    ++g_state.sent;
#ifdef DVH_DEV
    ++g_devGl.uniforms;
#endif
}

inline void useProgram(GLuint id) {
    if (id == g_state.curId && id != 0) return;
    glUseProgram(id);
    g_state.curId = id;
    g_state.cur = find(id, true);
}
inline void deleteProgram(GLuint id) {
    if (Prog* p = find(id, false)) { p->id = 0; p->e.clear(); }
    if (id && id == g_state.curId) { g_state.cur = nullptr; g_state.curId = 0; glUseProgram(0); }
    glDeleteProgram(id);
}

inline void uniform1f(GLint loc, GLfloat x) {
    if (loc < 0 || !note(g_state.cur, loc, &x, 1)) return;
    count(); glUniform1f(loc, x);
}
inline void uniform2f(GLint loc, GLfloat x, GLfloat y) {
    const GLfloat v[2] = {x, y};
    if (loc < 0 || !note(g_state.cur, loc, v, 2)) return;
    count(); glUniform2f(loc, x, y);
}
inline void uniform3f(GLint loc, GLfloat x, GLfloat y, GLfloat z) {
    const GLfloat v[3] = {x, y, z};
    if (loc < 0 || !note(g_state.cur, loc, v, 3)) return;
    count(); glUniform3f(loc, x, y, z);
}
inline void uniform4f(GLint loc, GLfloat x, GLfloat y, GLfloat z, GLfloat w) {
    const GLfloat v[4] = {x, y, z, w};
    if (loc < 0 || !note(g_state.cur, loc, v, 4)) return;
    count(); glUniform4f(loc, x, y, z, w);
}
inline void uniform1i(GLint loc, GLint x) {
    if (loc < 0 || !note(g_state.cur, loc, &x, 1)) return;
    count(); glUniform1i(loc, x);
}
inline void uniform1fv(GLint loc, GLsizei n, const GLfloat* v) {
    if (loc < 0 || n <= 0 || !note(g_state.cur, loc, v, size_t(n))) return;
    count(); glUniform1fv(loc, n, v);
}
inline void uniform2fv(GLint loc, GLsizei n, const GLfloat* v) {
    if (loc < 0 || n <= 0 || !note(g_state.cur, loc, v, size_t(n) * 2)) return;
    count(); glUniform2fv(loc, n, v);
}
inline void uniform3fv(GLint loc, GLsizei n, const GLfloat* v) {
    if (loc < 0 || n <= 0 || !note(g_state.cur, loc, v, size_t(n) * 3)) return;
    count(); glUniform3fv(loc, n, v);
}
inline void uniform4fv(GLint loc, GLsizei n, const GLfloat* v) {
    if (loc < 0 || n <= 0 || !note(g_state.cur, loc, v, size_t(n) * 4)) return;
    count(); glUniform4fv(loc, n, v);
}
inline void uniformMatrix4fv(GLint loc, GLsizei n, GLboolean transpose, const GLfloat* v) {
    if (loc < 0 || n <= 0) return;
    if (transpose) {  // (benutzt das Spiel nicht) nicht merken: den gemerkten Wert vergessen und immer schicken
        if (g_state.cur && size_t(loc) < g_state.cur->e.size()) g_state.cur->e[size_t(loc)].bits.clear();
    } else if (!note(g_state.cur, loc, v, size_t(n) * 16)) return;
    count(); glUniformMatrix4fv(loc, n, transpose, v);
}

// ---- Werte eines Programms in ein anderes übernehmen ----
// Eine gemeinsame Uniform zweier Programme: Ort in der Quelle (a) und im Ziel (b), GL-Typ, Zahl der Elemente (Felder > 1)
struct Sync { GLint a = -1, b = -1; GLenum type = 0; GLint size = 1; };

inline int components(GLenum type) {
    switch (type) {
        case GL_FLOAT: case GL_INT: case GL_BOOL: case GL_SAMPLER_2D: case GL_SAMPLER_3D: return 1;
        case GL_FLOAT_VEC2: return 2;
        case GL_FLOAT_VEC3: return 3;
        case GL_FLOAT_VEC4: return 4;
        case GL_FLOAT_MAT4: return 16;
        default: return 0;  // andere Typen benutzt das Spiel nicht: sie werden nicht übernommen
    }
}
inline bool isIntType(GLenum type) { return type == GL_INT || type == GL_BOOL || type == GL_SAMPLER_2D || type == GL_SAMPLER_3D; }

// Liste der Uniforms, die src und dst gemeinsam haben. Einmal nach dem Bauen der Programme; liest dabei für jede Uniform, die
// das Spiel in src noch nie gesetzt hat, einmalig den Wert von der Grafikeinheit (danach nie wieder).
inline void buildSync(GLuint src, GLuint dst, std::vector<Sync>& out) {
    out.clear();
    if (!src || !dst) return;
    Prog* ps = find(src, true);
    GLint cnt = 0;
    glGetProgramiv(src, GL_ACTIVE_UNIFORMS, &cnt);
    for (GLint i = 0; i < cnt; ++i) {
        char name[128];
        GLsizei len = 0;
        GLint size = 0;
        GLenum type = 0;
        glGetActiveUniform(src, GLuint(i), sizeof name, &len, &size, &type, name);
        std::string base(name, size_t(len));
        if (base.size() > 3 && base.compare(base.size() - 3, 3, "[0]") == 0) base.resize(base.size() - 3);
        const int comp = components(type);
        if (!comp || size < 1) continue;
        Sync u;
        u.a = glGetUniformLocation(src, base.c_str());
        u.b = glGetUniformLocation(dst, base.c_str());
        u.type = type;
        u.size = size;
        if (u.a < 0 || u.b < 0 || u.a >= MAX_LOC || !ps) continue;
        if (size_t(u.a) >= ps->e.size()) ps->e.resize(size_t(u.a) + 1);
        std::vector<GLfloat>& bits = ps->e[size_t(u.a)].bits;
        const size_t words = size_t(comp) * size_t(size);
        if (bits.size() != words) {  // noch nie (oder anders) gesetzt: Stand der Grafikeinheit holen
            bits.assign(words, 0.f);
            for (GLint k = 0; k < size; ++k) {
                const GLint lk = size > 1 ? glGetUniformLocation(src, (base + "[" + std::to_string(k) + "]").c_str()) : u.a;
                if (lk < 0) continue;
                if (isIntType(type)) { GLint iv[16] = {0}; glGetUniformiv(src, lk, iv); std::memcpy(&bits[size_t(k) * comp], iv, size_t(comp) * 4); }
                else { GLfloat fv[16] = {0}; glGetUniformfv(src, lk, fv); std::memcpy(&bits[size_t(k) * comp], fv, size_t(comp) * 4); }
            }
        }
        out.push_back(u);
    }
}
// Die Werte von src in das gerade benutzte Programm schreiben (nur was dort anders ist). Das Ziel muss gerade benutzt werden.
inline void syncFrom(GLuint src, const std::vector<Sync>& list) {
    const Prog* ps = find(src, false);
    if (!ps) return;
    for (const Sync& u : list) {
        if (size_t(u.a) >= ps->e.size()) continue;
        const std::vector<GLfloat>& bits = ps->e[size_t(u.a)].bits;
        const size_t words = size_t(components(u.type)) * size_t(u.size);
        if (bits.size() != words) continue;
        const GLfloat* f = bits.data();
        switch (u.type) {
            case GL_FLOAT: uniform1fv(u.b, u.size, f); break;
            case GL_FLOAT_VEC2: uniform2fv(u.b, u.size, f); break;
            case GL_FLOAT_VEC3: uniform3fv(u.b, u.size, f); break;
            case GL_FLOAT_VEC4: uniform4fv(u.b, u.size, f); break;
            case GL_FLOAT_MAT4: uniformMatrix4fv(u.b, u.size, GL_FALSE, f); break;
            default: { GLint iv; std::memcpy(&iv, bits.data(), 4); uniform1i(u.b, iv); break; }
        }
    }
}

}  // namespace glu

#undef glUseProgram
#undef glDeleteProgram
#define glUseProgram(p) glu::useProgram(p)
#define glDeleteProgram(p) glu::deleteProgram(p)
#define glUniform1f(...) glu::uniform1f(__VA_ARGS__)
#define glUniform2f(...) glu::uniform2f(__VA_ARGS__)
#define glUniform3f(...) glu::uniform3f(__VA_ARGS__)
#define glUniform4f(...) glu::uniform4f(__VA_ARGS__)
#define glUniform1i(...) glu::uniform1i(__VA_ARGS__)
#define glUniform1fv(...) glu::uniform1fv(__VA_ARGS__)
#define glUniform2fv(...) glu::uniform2fv(__VA_ARGS__)
#define glUniform3fv(...) glu::uniform3fv(__VA_ARGS__)
#define glUniform4fv(...) glu::uniform4fv(__VA_ARGS__)
#define glUniformMatrix4fv(...) glu::uniformMatrix4fv(__VA_ARGS__)
