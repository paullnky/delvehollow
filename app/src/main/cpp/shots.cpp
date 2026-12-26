// Weltbilder (Knopf SCREENSHOT im Weltmenü) und die GALERIE (ab 2.36). Aufbau und Ablauf beschreibt shots.h.
#include "game.h"
#include "core/Png.h"
#include <ctime>
#if defined(DVH_MAC)
#include <sys/stat.h>
#endif

static const char* ISO_VS = R"(#version 300 es
layout(location=0) in vec3 a_pos;
layout(location=1) in vec2 a_uv;
layout(location=2) in vec4 a_light;  // x = Helligkeit, y = Fackellicht, z = Phantomlicht, w = Lampen
layout(location=3) in float a_ao;
uniform mat4 u_m;
uniform vec3 u_o;
out vec2 v_uv;
out vec3 v_light;
out float v_top;
flat out vec4 v_ao;
void main() {
    gl_Position = u_m * vec4(a_pos - u_o, 1.0);
    v_uv = a_uv;
    vec3 l = vec3(a_light.x);
    l = max(l, a_light.y * vec3(1.0, 0.80, 0.52));
    l = max(l, a_light.z * vec3(0.55, 0.85, 1.0));
    v_light = max(l, vec3(a_light.w * 0.9));
    float p = floor(a_ao + 0.5);
    vec4 k = vec4(mod(p, 16.0), mod(floor(p / 16.0), 16.0), mod(floor(p / 256.0), 16.0), mod(floor(p / 4096.0), 16.0));
    v_ao = min(vec4(1.0), k * 0.07);
    v_top = 0.0;
})";
static const char* ISO_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
in vec3 v_light;
in float v_top;
flat in vec4 v_ao;
uniform sampler2D u_tex;
uniform float u_alpha;
out vec4 o_color;
void main() {
    vec4 c = texture(u_tex, v_uv);
    if (u_alpha > 0.99) { if (c.a < 0.5) discard; c.a = 1.0; } else c.a *= u_alpha;
    float d = 0.0;
    if (u_alpha > 0.99 && v_ao != vec4(0.0)) {
        vec2 l = clamp(fract(v_uv * 64.0), 0.0, 1.0);
        d = mix(mix(v_ao.x, v_ao.y, l.x), mix(v_ao.z, v_ao.w, l.x), l.y);
    }
    o_color = vec4(c.rgb * v_light * (1.0 - d) + v_top, c.a);
})";
static_assert(ATLAS_N == 64, "ISO_FS rechnet mit 64 Kacheln je Seite");

// ----- Chunks bauen (eigener Thread) -----
void Game::isoWork(IsoJob& J) {
    setpriority(PRIO_PROCESS, pid_t(syscall(SYS_gettid)), 5);  // das Spiel geht vor
    std::unique_ptr<wgen::Gen> gen;
    const int x0 = J.x0, z0 = J.z0, x1 = x0 + ISO_L, z1 = z0 + ISO_L;
    const int cx0 = World::floorDiv(x0, CX), cz0 = World::floorDiv(z0, CZ), cx1 = World::floorDiv(x1 - 1, CX), cz1 = World::floorDiv(z1 - 1, CZ);
    std::unordered_map<int64_t, std::vector<uint8_t>> parked(std::make_move_iterator(J.parked.begin()), std::make_move_iterator(J.parked.end()));
    std::unordered_map<int64_t, std::shared_ptr<const Chunk>> cut;
    // Chunk für das Bild: was außerhalb des Ausschnitts liegt, ist Luft (daraus entstehen von selbst die Schnittflächen)
    auto get = [&](int cx, int cz) -> std::shared_ptr<const Chunk> {
        const int64_t k = ckey(cx, cz);
        if (auto it = cut.find(k); it != cut.end()) return it->second;
        std::shared_ptr<Chunk> c;
        if (cx < cx0 || cz < cz0 || cx > cx1 || cz > cz1) c = std::make_shared<Chunk>(cx, cz);
        else if (auto h = J.have.find(k); h != J.have.end()) { c = h->second; J.have.erase(h); }
        else {
            if (!gen) { gen = std::make_unique<wgen::Gen>(int64_t(J.seed)); gen->setTerrain(J.terrain); gen->setWorldMode(J.worldMode); }
            c = std::make_shared<Chunk>(cx, cz);
            const auto sv = J.sdVer.find(k);
            gen->generate(cx, cz, c->raw(), c->biome.data(), c->rawMeta(), sv == J.sdVer.end() ? int(sulfur::SD_VER_LATEST) : sv->second);
            if (auto p = parked.find(k); p != parked.end()) {  // schon einmal verändert, gerade nicht geladen
                std::vector<uint8_t> d(static_cast<size_t>(Chunk::SIZE)), m(static_cast<size_t>(Chunk::META_BYTES));
                if (World::decodeRecord(p->second, d.data(), m.data())) { std::memcpy(c->raw(), d.data(), Chunk::SIZE); std::memcpy(c->rawMeta(), m.data(), Chunk::META_BYTES); }
            }
            for (const World::NetChange& n : J.net)
                if (World::floorDiv(n.x, CX) == cx && World::floorDiv(n.z, CZ) == cz) { c->set(n.x - cx * CX, n.y, n.z - cz * CZ, n.b); c->setMeta(n.x - cx * CX, n.y, n.z - cz * CZ, n.m); }
        }
        if (cx == cx0 || cz == cz0 || cx == cx1 || cz == cz1) {
            uint8_t* r = c->raw();
            for (int z = 0; z < CZ; ++z)
                for (int x = 0; x < CX; ++x) {
                    const int wx = cx * CX + x, wz = cz * CZ + z;
                    if (wx >= x0 && wx < x1 && wz >= z0 && wz < z1) continue;
                    for (int y = 0; y < CY; ++y) r[(size_t(y) * CZ + size_t(z)) * CX + size_t(x)] = AIR;
                }
        }
        c->compactMeta();
        c->scanLights();
        cut.emplace(k, c);
        return c;
    };
    // von hinten nach vorn: hinten liegt, wo x und z klein sind. So überdeckt sich beim Zuschauen nichts falsch und Zeilen, die niemand
    // mehr braucht, können weg.
    for (int cx = cx0; cx <= cx1 && !J.stop; ++cx) {
        for (int cz = cz0; cz <= cz1 && !J.stop; ++cz) {
            MeshSource s; s.cx = cx; s.cz = cz;
            for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) s.c[a + 1][b + 1] = get(cx + a, cz + b);
            Mesh m;
            buildMesh(s, *s.c[1][1], m);
            for (;;) {  // nicht zu weit vorarbeiten (Speicher)
                { std::lock_guard<std::mutex> l(J.mu); if (J.out.size() < 12 || J.stop) { J.out.push_back(std::move(m)); break; } }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            ++J.done;
        }
        for (int cz = cz0 - 1; cz <= cz1 + 1; ++cz) cut.erase(ckey(cx - 1, cz));
    }
    J.meshed = true;
}

// ----- Zuschneiden und schreiben (eigener Thread) -----
void Game::isoWrite(IsoJob& J) {
    const int w = J.w, h = J.h;
    int tx0 = w, tx1 = -1, ty0 = h, ty1 = -1;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if (J.px[(size_t(y) * w + x) * 4 + 3]) { tx0 = std::min(tx0, x); tx1 = std::max(tx1, x); ty0 = std::min(ty0, y); ty1 = std::max(ty1, y); }
    if (tx1 < 0) { J.failed = true; J.saved = true; return; }
    const int pad = std::max(8, w / 50), ow = tx1 - tx0 + 1 + 2 * pad, oh = ty1 - ty0 + 1 + 2 * pad;
    static const uint8_t SKY[3] = {146, 196, 240};
    std::vector<uint8_t> rgb(size_t(ow) * oh * 3);
    for (int y = 0; y < oh; ++y)
        for (int x = 0; x < ow; ++x) {
            const int sx = x - pad + tx0, sy = ty1 - (y - pad);  // GL: Zeile 0 unten
            const uint8_t* p = sx >= 0 && sy >= 0 && sx < w && sy < h ? &J.px[(size_t(sy) * w + sx) * 4] : nullptr;
            uint8_t* o = &rgb[(size_t(y) * ow + x) * 3];
            for (int c = 0; c < 3; ++c) o[c] = p && p[3] ? p[c] : SKY[c];
        }
    std::vector<uint8_t>().swap(J.px);
    // Vorschaubild: gemittelt, Kopf mit Breite und Höhe
    const int tw = std::min(GAL_TH, ow), th = std::max(1, int(int64_t(oh) * tw / ow));
    std::vector<uint8_t> t; putU32(t, uint32_t(tw)); putU32(t, uint32_t(th));
    for (int y = 0; y < th; ++y)
        for (int x = 0; x < tw; ++x) {
            const int ax = int(int64_t(x) * ow / tw), bx = std::max(ax + 1, int(int64_t(x + 1) * ow / tw)), ay = int(int64_t(y) * oh / th), by = std::max(ay + 1, int(int64_t(y + 1) * oh / th));
            uint32_t s[3] = {}, n = 0;
            for (int q = ay; q < by; ++q) for (int p = ax; p < bx; ++p, ++n) for (int c = 0; c < 3; ++c) s[c] += rgb[(size_t(q) * ow + p) * 3 + size_t(c)];
            for (uint32_t v : s) t.push_back(uint8_t(v / n));
        }
    std::vector<uint8_t> f;
    png::encode(rgb.data(), ow, oh, f);
    J.ow = ow; J.oh = oh;
    if (!writeFileAll(J.path + ".png", f) || !writeFileAll(J.path + ".thm", t)) { std::remove((J.path + ".png").c_str()); std::remove((J.path + ".thm").c_str()); J.failed = true; }
    J.saved = true;
}

// ----- Start -----
void Game::isoStart() {
    if (iso) { mpNote(lang::tr("DER LETZTE SCREENSHOT IST NOCH IN ARBEIT")); return; }
    if (!worldInit) return;
    auto J = std::make_unique<IsoJob>();
    J->x0 = int(std::floor(pos.x)) - ISO_L / 2; J->z0 = int(std::floor(pos.z)) - ISO_L / 2;
    J->seed = world.seed(); J->terrain = world.terrain(); J->worldMode = world.worldMode();
    const int cx0 = World::floorDiv(J->x0, CX), cz0 = World::floorDiv(J->z0, CZ), cx1 = World::floorDiv(J->x0 + ISO_L - 1, CX), cz1 = World::floorDiv(J->z0 + ISO_L - 1, CZ);
    for (int cx = cx0; cx <= cx1; ++cx)
        for (int cz = cz0; cz <= cz1; ++cz) {
            ++J->total;
            if (const Chunk* c = world.find(cx, cz)) { J->have.emplace(ckey(cx, cz), std::make_shared<Chunk>(*c)); continue; }
            const std::vector<uint8_t>* rec = nullptr;
            world.parkedRecord(cx, cz, rec);
            if (rec) J->parked.push_back({ckey(cx, cz), *rec});
            world.pendingChanges(cx, cz, J->net);
            J->sdVer.emplace(ckey(cx, cz), world.sdVerFor(cx, cz));
        }
    // Tiere im Ausschnitt (der Spieler und Mitspieler sind keine Tiere und bleiben weg)
    collectMobVerts(nullptr, float(ISO_L / 2 - 2));
    for (auto& v : mobVerts) J->mobs.insert(J->mobs.end(), v.begin(), v.end());
    const std::time_t t = std::time(nullptr);
    char b[32];
    std::strftime(b, sizeof b, "%Y%m%d_%H%M%S", std::localtime(&t));
    J->name = b;
    J->path = dataDir() + "/shot_" + J->name;
    J->world = curSlot >= 0 ? worldName(curSlot) : std::string(lang::tr("MEHRSPIELER"));
    if (!isoTarget(*J)) { mpNote(lang::tr("SCREENSHOT FEHLGESCHLAGEN")); return; }
    IsoJob* p = J.get();
    J->th = std::thread([p] { isoWork(*p); });
    iso = std::move(J);
    isoNoteT = 0.0;
}

bool Game::isoTarget(IsoJob& J) {
    if (!isoProg) {
        isoProg = buildProgram(ISO_VS, ISO_FS);
        if (!isoProg) return false;
        uIsoM = glGetUniformLocation(isoProg, "u_m"); uIsoTex = glGetUniformLocation(isoProg, "u_tex");
        uIsoA = glGetUniformLocation(isoProg, "u_alpha"); uIsoO = glGetUniformLocation(isoProg, "u_o");
        glGenVertexArrays(1, &isoVao); glGenBuffers(1, &isoVbo); glGenBuffers(1, &isoIbo);
    }
    GLint mt = 2048, mr = 2048;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt); glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &mr);
    const int lim = std::min(int(mt), int(mr));
    while (glGetError() != GL_NO_ERROR) {}
    bool ok = false;
    for (int a = 8; a >= 3 && !ok; --a) {  // passt das große Bild nicht in den Speicher, eine Nummer kleiner
        const float s = float(a) * std::sqrt(2.f);  // Bildpunkte je Block (quer zur Blickrichtung)
        J.a = a; J.w = 2 * a * ISO_L; J.h = a * ISO_L + int(std::ceil(float(CY) * 0.8660254f * s)) + 4;
        if (J.w > lim || J.h > lim) continue;
        glGenRenderbuffers(1, &J.col); glBindRenderbuffer(GL_RENDERBUFFER, J.col); glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, J.w, J.h);
        glGenRenderbuffers(1, &J.dep); glBindRenderbuffer(GL_RENDERBUFFER, J.dep); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, J.w, J.h);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glGenFramebuffers(1, &J.fbo); glBindFramebuffer(GL_FRAMEBUFFER, J.fbo);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, J.col);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, J.dep);
        ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE && glGetError() == GL_NO_ERROR;
        if (ok) {
            const GLboolean sc = glIsEnabled(GL_SCISSOR_TEST);
            glDisable(GL_SCISSOR_TEST); glDepthMask(GL_TRUE); glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glClearColor(146.f / 255.f, 196.f / 255.f, 240.f / 255.f, 0.f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            if (sc) glEnable(GL_SCISSOR_TEST);
        } else {
            while (glGetError() != GL_NO_ERROR) {}
            glDeleteFramebuffers(1, &J.fbo); glDeleteRenderbuffers(1, &J.col); glDeleteRenderbuffers(1, &J.dep);
            J.fbo = J.col = J.dep = 0;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    if (!ok) return false;
    // Bild: x = (X - Z) * a, y = Y * cos 30 * s - (X + Z) * a / 2; Tiefe entlang der Blickrichtung (-1, -tan 30 * Wurzel 2, -1)
    const float s = float(J.a) * std::sqrt(2.f), kx = 2.f / float(J.w), ky = 2.f / float(J.h), L = float(ISO_L), c30 = 0.8660254f;
    float* m = J.m;
    m[0] = float(J.a) * kx; m[8] = -float(J.a) * kx;
    m[1] = m[9] = -0.5f * float(J.a) * ky; m[5] = c30 * s * ky; m[13] = -1.f + (float(J.a) * L + 2.f) * ky;
    const float dn = -(2.f * L * c30 * 0.70710678f + float(CY) * 0.5f + 8.f), df = 8.f;  // Abstand entlang der Blickrichtung: nah negativ
    const float kz = 2.f / (df - dn);
    m[2] = m[10] = -c30 * 0.70710678f * kz; m[6] = -0.5f * kz; m[14] = -1.f - dn * kz;
    m[15] = 1.f;
    return true;
}

void Game::isoDraw(IsoJob& J, const std::vector<Vertex>& v, const std::vector<uint32_t>* i) {
    (void)J;
    if (v.empty() || (i && i->empty())) return;
    glBindBuffer(GL_ARRAY_BUFFER, isoVbo);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * sizeof(Vertex)), v.data(), GL_STREAM_DRAW);
    if (!i) { glDrawArrays(GL_TRIANGLES, 0, GLsizei(v.size())); return; }
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(i->size() * 4), i->data(), GL_STREAM_DRAW);
    glDrawElements(GL_TRIANGLES, GLsizei(i->size()), GL_UNSIGNED_INT, nullptr);
}

void Game::isoTick() {
    if (!iso) return;
    IsoJob& J = *iso;
    if (J.phase < 3) {
        const GLboolean sc = glIsEnabled(GL_SCISSOR_TEST), bl = glIsEnabled(GL_BLEND), cu = glIsEnabled(GL_CULL_FACE), de = glIsEnabled(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, J.fbo);
        glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glEnable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE); glDepthFunc(GL_LESS); glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glViewport(0, 0, J.w, J.h);
        glUseProgram(isoProg);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
        glUniform1i(uIsoTex, 0); glUniform1f(uIsoA, 1.f); glUniformMatrix4fv(uIsoM, 1, GL_FALSE, J.m);
        glUniform3f(uIsoO, float(J.x0), 0.f, float(J.z0));
        glBindVertexArray(isoVao);
        glBindBuffer(GL_ARRAY_BUFFER, isoVbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, isoIbo);
        const GLsizei st = sizeof(Vertex);
        auto at = [](size_t o) { return reinterpret_cast<const void*>(o); };
        for (GLuint k = 0; k < 4; ++k) glEnableVertexAttribArray(k);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, st, at(offsetof(Vertex, x)));
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, st, at(offsetof(Vertex, u)));
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, st, at(offsetof(Vertex, ao)));
        const double t0 = now();
        if (J.phase == 0) {
            static std::vector<Vertex> lit;
            for (;;) {
                Mesh m;
                {
                    std::lock_guard<std::mutex> l(J.mu);
                    if (J.out.empty()) { if (J.meshed) J.phase = 1; break; }
                    m = std::move(J.out.front()); J.out.pop_front();
                }
                // Licht: Helligkeit, Fackel, Phantomlicht, Lampen in einem Attribut (shade, torch, blue, lamp liegen nicht nebeneinander)
                for (auto* V : {&m.vertices, &m.wvertices}) for (Vertex& q : *V) { q.sky = q.blue; q.blue = q.lamp; }
                glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, st, at(offsetof(Vertex, shade)));
                isoDraw(J, m.vertices, &m.indices);
                if (!m.windices.empty()) {
                    const Vertex& q = m.wvertices[0];
                    J.water.push_back({std::move(m.wvertices), std::move(m.windices), std::floor(q.x / 16.f) + std::floor(q.z / 16.f)});
                }
                if (now() - t0 > (mode == Mode::PLAY ? 0.005 : 0.014)) break;
            }
            if (J.phase == 1) {
                if (J.th.joinable()) J.th.join();
                if (!J.mobs.empty()) {
                    glDisable(GL_CULL_FACE);
                    for (Vertex& q : J.mobs) { q.sky = q.blue; q.blue = q.lamp; q.ao = 0.f; }
                    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, st, at(offsetof(Vertex, shade)));
                    isoDraw(J, J.mobs, nullptr);
                    glEnable(GL_CULL_FACE);
                }
                std::sort(J.water.begin(), J.water.end(), [](const IsoJob::W& a, const IsoJob::W& b) { return a.d < b.d; });  // von hinten nach vorn
            }
        } else if (J.phase == 1) {
            glEnable(GL_BLEND);
            glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glUniform1f(uIsoA, 0.80f);
            glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, st, at(offsetof(Vertex, shade)));
            for (const IsoJob::W& w : J.water) isoDraw(J, w.v, &w.i);
            J.water.clear();
            glDepthMask(GL_TRUE);
            J.px.resize(size_t(J.w) * size_t(J.h) * 4);
            J.phase = 2;
        } else {  // zeilenweise zurücklesen, damit kein Bild lange hängt
            const int n = std::min(384, J.h - J.readY);
            glPixelStorei(GL_PACK_ALIGNMENT, 4);
            glReadPixels(0, J.readY, J.w, n, GL_RGBA, GL_UNSIGNED_BYTE, &J.px[size_t(J.readY) * size_t(J.w) * 4]);
            J.readY += n;
        }
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(0);
        if (sc) glEnable(GL_SCISSOR_TEST);
        if (bl) glEnable(GL_BLEND); else glDisable(GL_BLEND);
        if (cu) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        if (de) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        glViewport(insL, insB, W, H);
        if (J.phase == 2 && J.readY >= J.h) {
            glDeleteFramebuffers(1, &J.fbo); glDeleteRenderbuffers(1, &J.col); glDeleteRenderbuffers(1, &J.dep);
            glBindBuffer(GL_ARRAY_BUFFER, isoVbo); glBufferData(GL_ARRAY_BUFFER, 4, nullptr, GL_STREAM_DRAW); glBindBuffer(GL_ARRAY_BUFFER, 0);
            J.fbo = J.col = J.dep = 0;
            J.phase = 3;
            IsoJob* p = &J;
            J.th = std::thread([p] { isoWrite(*p); });
        }
    } else if (J.saved) {
        J.th.join();
        if (J.failed) mpNote(lang::tr("SCREENSHOT FEHLGESCHLAGEN"));
        else {
            loadShots();
            shots.insert(shots.begin(), Shot{J.name, J.world, (long long)std::time(nullptr), J.ow, J.oh});
            saveShots();
            shotToDevice(J.path + ".png", "Delvehollow_" + J.name + ".png");
            mpNote(lang::tr("SCREENSHOT GESPEICHERT"));
            sfx.playFx(FX_POP, 0.6f);
        }
        iso.reset();
        return;
    }
    if (now() >= isoNoteT) {  // Fortschritt
        isoNoteT = now() + 0.25;
        const int pc = J.phase == 0 ? int(80.f * float(J.done) / float(std::max(1, J.total))) : J.phase < 3 ? 85 : 92;
        char b[64];
        std::snprintf(b, sizeof b, lang::tr("SCREENSHOT WIRD ERSTELLT: %d PROZENT"), pc);
        mpNote(b, 1.5);
    }
}

void Game::isoCancel() {
    if (galLoad) { if (galLoad->th.joinable()) galLoad->th.join(); galLoad.reset(); }
    if (!iso) return;
    iso->stop = true;
    if (iso->th.joinable()) iso->th.join();
    if (iso->phase == 3 && iso->saved && !iso->failed) {  // Datei ist schon geschrieben
        loadShots();
        shots.insert(shots.begin(), Shot{iso->name, iso->world, (long long)std::time(nullptr), iso->ow, iso->oh});
        saveShots();
    }
    iso.reset();
}

// ----- in die Bilder des Geräts -----
void Game::shotToDevice(const std::string& path, const std::string& file) {
#if defined(DVH_UWP)
    (void)path; (void)file;  // Xbox: eine App darf dort nicht in die Aufnahmen schreiben; das Bild liegt im App-Ordner
#elif defined(DVH_MAC)
    const char* home = std::getenv("HOME");
    if (!home) return;
    const std::string dir = std::string(home) + "/Pictures/Delvehollow";
    mkdir(dir.c_str(), 0755);
    std::vector<uint8_t> d;
    if (readFileAll(path, d)) writeFileAll(dir + "/" + file, d);
#else
    if (!app || !app->activity) return;
    JNIEnv* env = nullptr;
    JavaVM* vm = app->activity->vm;
    if (!vm || vm->AttachCurrentThread(&env, nullptr) != 0 || !env) return;
    auto bad = [&]() { if (env->ExceptionCheck()) { env->ExceptionClear(); return true; } return false; };
    jobject act = app->activity->clazz;
    jclass ac = env->GetObjectClass(act);
    jmethodID gcl = ac ? env->GetMethodID(ac, "getClassLoader", "()Ljava/lang/ClassLoader;") : nullptr;
    jobject cl = (!bad() && gcl) ? env->CallObjectMethod(act, gcl) : nullptr;
    jclass clc = (!bad() && cl) ? env->FindClass("java/lang/ClassLoader") : nullptr;
    jmethodID lc = (!bad() && clc) ? env->GetMethodID(clc, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : nullptr;
    jstring cn = (!bad() && lc) ? env->NewStringUTF("com.example.delvehollow.ShotSaver") : nullptr;
    jclass sc = (!bad() && cn) ? static_cast<jclass>(env->CallObjectMethod(cl, lc, cn)) : nullptr;
    jmethodID sv = (!bad() && sc) ? env->GetStaticMethodID(sc, "save", "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)V") : nullptr;
    if (!bad() && sv) env->CallStaticVoidMethod(sc, sv, act, env->NewStringUTF(path.c_str()), env->NewStringUTF(file.c_str()));
    bad();
    vm->DetachCurrentThread();
#endif
}

// ----- Liste der Bilder: je Zeile Name, Zeit, Breite, Höhe und Welt -----
void Game::loadShots() {
    if (shotsLoaded) return;
    shotsLoaded = true;
    shots.clear();
    std::vector<uint8_t> d;
    if (!readFileAll(shotsPath(), d)) return;
    std::string line;
    d.push_back('\n');
    for (uint8_t c : d) {
        if (c != '\n') { if (c != '\r') line += char(c); continue; }
        char n[32]; long long t = 0; int w = 0, h = 0, at = 0;
        if (std::sscanf(line.c_str(), "%31s %lld %d %d %n", n, &t, &w, &h, &at) >= 4 && at > 0) shots.push_back(Shot{n, line.substr(size_t(at)), t, w, h});
        line.clear();
    }
}
void Game::saveShots() const {
    std::string s;
    for (const Shot& e : shots) s += e.name + " " + std::to_string(e.when) + " " + std::to_string(e.w) + " " + std::to_string(e.h) + " " + e.world + "\n";
    writeFileAll(shotsPath(), std::vector<uint8_t>(s.begin(), s.end()));
}

// ----- Galerie -----
void Game::openGallery() { loadShots(); galPage = 0; galView = -1; galZoom = 0; galDelT = -1e9; mode = Mode::GALLERY; }

void Game::galClose() {
    for (GalTex& t : galTh) { if (t.id) glDeleteTextures(1, &t.id); t = GalTex(); }
    if (galBig.id) glDeleteTextures(1, &galBig.id);
    galBig = GalTex();
}

void Game::galBack() {
    sfx.playFx(FX_CLICK, 0.6f);
    pad.fsel = -1; galDrag = false; galDelT = -1e9;
    if (galView >= 0) { galPage = galView / GAL_PAGE; galView = -1; return; }
    galClose();
    mode = Mode::MENU;
}

Game::GalGeo Game::galGeo() const {
    GalGeo g{};
    float ax, ay, as; backArrowRect(ax, ay, as);
    g.gx = H * 0.030f; g.gy = H * 0.024f;
    g.y0 = ay + as + H * 0.030f;
    const float avail = std::min(W - 2.f * ax, H * 1.70f);
    g.cw = std::floor((avail - 2.f * g.gx) / 3.f); g.ch = std::floor((H * 0.965f - g.y0 - g.gy) / 2.f);
    g.x0 = std::floor((W - avail) * 0.5f);
    g.navS = as; g.navY = ay; g.nextX = W - ax - as; g.prevX = g.nextX - as - H * 0.02f;
    // großes Bild: Leiste unten mit Verkleinern, Vergrößern, Löschen
    g.bh = H * 0.0963f; g.by = H - g.bh - H * 0.0444f; g.bw = g.bh;
    g.bx[0] = ax; g.bx[1] = ax + g.bh + H * 0.02f; g.bx[2] = W - ax - H * 0.42f;
    return g;
}

void Game::galUpload(GalTex& t, const std::string& name, const uint8_t* rgb, int w, int h) {
    GLint mt = 2048;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &mt);
    std::vector<uint8_t> half;
    while (w > mt || h > mt) {
        const int nw = w / 2, nh = h / 2;
        std::vector<uint8_t> q(size_t(nw) * nh * 3);
        for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) for (int c = 0; c < 3; ++c) q[(size_t(y) * nw + x) * 3 + size_t(c)] = rgb[(size_t(y) * 2 * w + x * 2) * 3 + size_t(c)];
        half.swap(q); rgb = half.data(); w = nw; h = nh;
    }
    if (!t.id) glGenTextures(1, &t.id);
    glBindTexture(GL_TEXTURE_2D, t.id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, tex);
    t.w = w; t.h = h; t.name = name;
}

void Game::galSetView(int i) {
    galView = i; galZoom = 0; galX = galY = 0.5f; galDrag = false; galDelT = -1e9;
}

// Lage des großen Bildes auf dem Bildschirm
void Game::galFit(int w, int h, float& x, float& y, float& dw, float& dh) {
    static const float Z[4] = {1.f, 2.f, 4.f, 8.f};
    const float s = std::min(float(W) / float(w), float(H) * 0.82f / float(h)) * Z[galZoom], cy = float(H) * (galZoom ? 0.5f : 0.57f);  // ganz: unter der Kopfzeile
    dw = float(w) * s; dh = float(h) * s;
    const float mx = std::min(0.5f, 0.5f * float(W) / dw), my = std::min(0.5f, 0.5f * float(H) / dh);  // nicht über den Rand hinaus
    galX = dw <= float(W) ? 0.5f : std::max(mx, std::min(1.f - mx, galX));
    galY = dh <= float(H) ? 0.5f : std::max(my, std::min(1.f - my, galY));
    x = float(W) * 0.5f - galX * dw; y = cy - galY * dh;
}

void Game::drawGallery() {
    loadShots();
    const GalGeo g = galGeo();
    auto image = [&](const GalTex& t, float x, float y, float w, float h) {
        const float v[8] = {x, y, x + w, y, x, y + h, x + w, y + h}, uv[8] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};
        uiFlush();
        glBindTexture(GL_TEXTURE_2D, t.id);
        uiQuad(v, uv, 1.f, 1.f, 1.f, 1.f);
        uiFlush();
        glBindTexture(GL_TEXTURE_2D, tex);
    };
    if (galLoad && galLoad->done) {
        galLoad->th.join();
        if (galLoad->ok && galView >= 0 && galView < int(shots.size()) && shots[size_t(galView)].name == galLoad->name) { uiFlush(); galUpload(galBig, galLoad->name, galLoad->rgb.data(), galLoad->w, galLoad->h); }
        else if (!galLoad->ok) galBig.name = galLoad->name;  // Datei fehlt oder ist beschädigt: das Vorschaubild bleibt
        galLoad.reset();
    }
    if (galView >= int(shots.size())) galView = -1;
    galPage = std::max(0, std::min(galPages() - 1, galPage));
    const int first = galView >= 0 ? galView / GAL_PAGE * GAL_PAGE : galPage * GAL_PAGE;
    for (int k = 0; k < GAL_PAGE && first + k < int(shots.size()); ++k) {  // Vorschaubilder dieser Seite
        const std::string& n = shots[size_t(first + k)].name;
        if (galTh[k].name == n) continue;
        std::vector<uint8_t> d;
        uint32_t w = 0, h = 0;
        const uint8_t* p = nullptr;
        if (readFileAll(shotFile(n, ".thm"), d) && !d.empty()) { p = d.data(); if (!getU32(p, d.data() + d.size(), w) || !getU32(p, d.data() + d.size(), h)) w = 0; }
        uiFlush();
        if (w > 0 && h > 0 && w <= 2048 && h <= 4096 && d.size() == 8 + size_t(w) * h * 3) galUpload(galTh[k], n, p, int(w), int(h));
        else { galTh[k].name = n; galTh[k].w = 0; }
    }
    if (galView >= 0) {
        const Shot& e = shots[size_t(galView)];
        if (galBig.name != e.name && !galLoad) {
            galLoad = std::make_unique<GalLoad>();
            galLoad->name = e.name;
            GalLoad* L = galLoad.get();
            const std::string path = shotFile(e.name, ".png");
            L->th = std::thread([L, path] { std::vector<uint8_t> f; L->ok = readFileAll(path, f) && png::decode(f, L->w, L->h, L->rgb); L->done = true; });
        }
        const GalTex& th = galTh[galView - first];
        const GalTex& t = galBig.name == e.name && galBig.w > 0 && galBig.id ? galBig : th;
        rect(0.f, 0.f, float(W), float(H), 146.f / 255.f, 196.f / 255.f, 240.f / 255.f, 1.f);
        if (t.w > 0) { float x, y, w, h; galFit(t.w, t.h, x, y, w, h); image(t, x, y, w, h); }
        drawBackArrow();
        uiArrowBtn(g.prevX, g.navY, g.navS, true, galView > 0);
        uiArrowBtn(g.nextX, g.navY, g.navS, false, galView + 1 < int(shots.size()));
        const float ip = std::max(1.f, std::floor(H * 0.0062f));
        for (int k = 0; k < 2; ++k) {
            const bool can = k == 0 ? galZoom > 0 : galZoom < 3;
            uiBox(g.bx[k], g.by, g.bh, g.bh, can ? UB_PANEL : UB_OFF);
            uiIcon(k == 0 ? UI_MINUS : UI_PLUS, g.bx[k] + g.bh * 0.5f, g.by + g.bh * 0.5f, ip, can ? UC::ORANGE : UC::LILAC);
        }
        if (now() - galDelT > 4.0) galDelT = -1e9;
        const char* dl = galDelT > 0.0 ? "WIRKLICH LOESCHEN" : "LOESCHEN";
        uiButton(g.bx[2], g.by, H * 0.42f, g.bh, dl, fitPx(lang::tr("WIRKLICH LOESCHEN"), H * 0.42f * 0.86f, std::floor(H * 0.0048f)), galDelT > 0.0 ? UB_RED : UB_PANEL);
        const std::string info = e.world + " - " + dateText(e.when);
        const float px = fitPx(info.c_str(), W * 0.40f, std::floor(H * 0.0048f)), tw = textW(info.c_str(), px) + H * 0.05f;
        uiBox((W - tw) * 0.5f, g.navY, tw, g.navS, UB_PANEL);
        drawTextC(info.c_str(), W * 0.5f, std::floor(g.navY + (g.navS - 7.f * px) * 0.5f), px, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
        return;
    }
    drawBackArrow();
    uiHeading("GALERIE", W * 0.5f);
    if (shots.empty()) {
        drawTextShadowC(lang::tr("NOCH KEINE SCREENSHOTS"), W * 0.5f, H * 0.46f, fitPx(lang::tr("NOCH KEINE SCREENSHOTS"), W * 0.8f, std::floor(H * 0.0062f)), 1.f, 0.96f, 0.91f);
        const char* t = lang::tr("IM SPIEL: MENU, DANN SCREENSHOT");
        drawTextShadowC(t, W * 0.5f, H * 0.55f, fitPx(t, W * 0.8f, std::floor(H * 0.0048f)), 0.79f, 0.75f, 0.88f);
    }
    float px = std::max(1.f, std::floor(H * 0.0044f));
    for (int k = 0; k < GAL_PAGE && first + k < int(shots.size()); ++k)
        px = std::min(px, fitPx((shots[size_t(first + k)].world + " - " + dateText(shots[size_t(first + k)].when)).c_str(), g.cw * 0.92f, px));
    for (int k = 0; k < GAL_PAGE && first + k < int(shots.size()); ++k) {
        const Shot& e = shots[size_t(first + k)];
        float x, y; galCell(g, k, x, y);
        uiBox(x, y, g.cw, g.ch, UB_PANEL);
        const float m = std::floor(H * 0.012f), th = 7.f * px + 2.f * m, iw = g.cw - 2.f * m, ih = g.ch - m - th;
        if (galTh[k].w > 0) {
            const float s = std::min(iw / float(galTh[k].w), ih / float(galTh[k].h)), w = std::floor(float(galTh[k].w) * s), h = std::floor(float(galTh[k].h) * s);
            rect(x + m, y + m, iw, ih, 146.f / 255.f, 196.f / 255.f, 240.f / 255.f, 1.f);
            image(galTh[k], std::floor(x + m + (iw - w) * 0.5f), std::floor(y + m + (ih - h) * 0.5f), w, h);
        }
        const std::string info = e.world + " - " + dateText(e.when);
        drawTextC(info.c_str(), x + g.cw * 0.5f, std::floor(y + g.ch - th + m), px, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
    }
    if (galPages() > 1) {
        uiArrowBtn(g.prevX, g.navY, g.navS, true, galPage > 0);
        uiArrowBtn(g.nextX, g.navY, g.navS, false, galPage + 1 < galPages());
    }
}

void Game::galTap(float x, float y) {
    if (backArrowHit(x, y)) { galBack(); return; }
    const GalGeo g = galGeo();
    auto in = [&](float a, float b, float w, float h) { return x >= a && x <= a + w && y >= b && y <= b + h; };
    const bool prev = in(g.prevX, g.navY, g.navS, g.navS), next = in(g.nextX, g.navY, g.navS, g.navS);
    if (galView < 0) {
        if (galPages() > 1 && prev && galPage > 0) { --galPage; sfx.playFx(FX_CLICK, 0.5f); return; }
        if (galPages() > 1 && next && galPage + 1 < galPages()) { ++galPage; sfx.playFx(FX_CLICK, 0.5f); return; }
        for (int k = 0; k < GAL_PAGE && galPage * GAL_PAGE + k < int(shots.size()); ++k) {
            float cx, cy; galCell(g, k, cx, cy);
            if (in(cx, cy, g.cw, g.ch)) { sfx.playFx(FX_CLICK, 0.6f); pad.fsel = -1; galSetView(galPage * GAL_PAGE + k); return; }
        }
        return;
    }
    if (prev) { if (galView > 0) { sfx.playFx(FX_CLICK, 0.5f); galSetView(galView - 1); } return; }
    if (next) { if (galView + 1 < int(shots.size())) { sfx.playFx(FX_CLICK, 0.5f); galSetView(galView + 1); } return; }
    if (in(g.bx[0], g.by, g.bh, g.bh)) { if (galZoom > 0) { --galZoom; sfx.playFx(FX_CLICK, 0.5f); } return; }
    if (in(g.bx[1], g.by, g.bh, g.bh)) { if (galZoom < 3) { ++galZoom; sfx.playFx(FX_CLICK, 0.5f); } return; }
    if (in(g.bx[2], g.by, H * 0.42f, g.bh)) {
        sfx.playFx(FX_CLICK, 0.6f);
        if (galDelT < 0.0 || now() - galDelT > 4.0) { galDelT = now(); return; }
        const Shot e = shots[size_t(galView)];
        std::remove(shotFile(e.name, ".png").c_str()); std::remove(shotFile(e.name, ".thm").c_str());
        shots.erase(shots.begin() + galView);
        saveShots();
        pad.fsel = -1;
        if (shots.empty()) { galView = -1; galDelT = -1e9; } else galSetView(std::min(galView, int(shots.size()) - 1));
        return;
    }
    galDrag = true; galDX = x; galDY = y;
}

void Game::galMove(float x, float y) {
    if (!galDrag || galView < 0) return;
    const Shot& e = shots[size_t(galView)];
    float a, b, w, h; galFit(std::max(1, e.w), std::max(1, e.h), a, b, w, h);
    galX -= (x - galDX) / w; galY -= (y - galDY) / h;
    galDX = x; galDY = y;
}

void Game::galPad() {
    if (galView >= 0) {
        if (padPressed(PB_LB) && galView > 0) { galSetView(galView - 1); sfx.playFx(FX_CLICK, 0.5f); }
        if (padPressed(PB_RB) && galView + 1 < int(shots.size())) { galSetView(galView + 1); sfx.playFx(FX_CLICK, 0.5f); }
        const float dz = 0.18f;
        if (std::fabs(pad.rx) > dz) galX += pad.rx * 0.012f / float(1 << galZoom);
        if (std::fabs(pad.ry) > dz) galY += pad.ry * 0.012f / float(1 << galZoom);
        return;
    }
    if (padPressed(PB_LB) && galPage > 0) { --galPage; sfx.playFx(FX_CLICK, 0.5f); }
    if (padPressed(PB_RB) && galPage + 1 < galPages()) { ++galPage; sfx.playFx(FX_CLICK, 0.5f); }
}
