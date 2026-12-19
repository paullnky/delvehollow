#pragma once
// Nur in Entwickler-Builds (-DDVH_DEV, siehe tools/ im Projektordner): zählt die Aufrufe an die Grafikschnittstelle je Bild,
// damit sich Änderungen am Zeichnen unabhängig vom Gerät vergleichen lassen. Im normalen Spiel ist diese Datei nicht dabei.
// Die Zähler liest der Entwickler-Haken (dev/DevHook.inc) für seine Messungen.
struct DevGl {
    long uniforms = 0;   // glUniform*
    long gets = 0;       // glGetUniform* (wartet auf den Grafiktreiber)
    long draws = 0;      // glDrawElements / glDrawArrays
    long bufCalls = 0;   // glBufferData / glBufferSubData
    long bufBytes = 0;
    long texCalls = 0;   // glTexImage* / glTexSubImage*
    long vaoBinds = 0, progBinds = 0;
};
inline DevGl g_devGl;

#define glGetUniformfv(...) (++g_devGl.gets, glGetUniformfv(__VA_ARGS__))
#define glGetUniformiv(...) (++g_devGl.gets, glGetUniformiv(__VA_ARGS__))
#define glDrawElements(...) (++g_devGl.draws, glDrawElements(__VA_ARGS__))
#define glDrawArrays(...) (++g_devGl.draws, glDrawArrays(__VA_ARGS__))
#define glBufferData(target, size, data, usage) (++g_devGl.bufCalls, g_devGl.bufBytes += long(size), glBufferData(target, size, data, usage))
#define glBufferSubData(target, off, size, data) (++g_devGl.bufCalls, g_devGl.bufBytes += long(size), glBufferSubData(target, off, size, data))
#define glTexImage2D(...) (++g_devGl.texCalls, glTexImage2D(__VA_ARGS__))
#define glTexSubImage2D(...) (++g_devGl.texCalls, glTexSubImage2D(__VA_ARGS__))
#define glTexSubImage3D(...) (++g_devGl.texCalls, glTexSubImage3D(__VA_ARGS__))
#define glBindVertexArray(...) (++g_devGl.vaoBinds, glBindVertexArray(__VA_ARGS__))
#define glUseProgram(...) (++g_devGl.progBinds, glUseProgram(__VA_ARGS__))
#ifndef DVH_UNIFORM_CACHE  // (mit dem Uniform-Speicher ab 2.19 zählt dieser selbst)
#define glUniform1f(...) (++g_devGl.uniforms, glUniform1f(__VA_ARGS__))
#define glUniform2f(...) (++g_devGl.uniforms, glUniform2f(__VA_ARGS__))
#define glUniform3f(...) (++g_devGl.uniforms, glUniform3f(__VA_ARGS__))
#define glUniform4f(...) (++g_devGl.uniforms, glUniform4f(__VA_ARGS__))
#define glUniform1i(...) (++g_devGl.uniforms, glUniform1i(__VA_ARGS__))
#define glUniform1fv(...) (++g_devGl.uniforms, glUniform1fv(__VA_ARGS__))
#define glUniform2fv(...) (++g_devGl.uniforms, glUniform2fv(__VA_ARGS__))
#define glUniform3fv(...) (++g_devGl.uniforms, glUniform3fv(__VA_ARGS__))
#define glUniform4fv(...) (++g_devGl.uniforms, glUniform4fv(__VA_ARGS__))
#define glUniformMatrix4fv(...) (++g_devGl.uniforms, glUniformMatrix4fv(__VA_ARGS__))
#endif
