// The few OpenGL functions a shader needs beyond Windows' own header. An example file: copy it into your mod and change it.
#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <utility>
#pragma comment(lib, "opengl32.lib")

namespace gl {
#define GL_FUNCTIONS(X)                                                                       \
    X(GLuint, CreateShader, (GLenum)) X(void, ShaderSource, (GLuint, GLsizei, const char* const*, const GLint*)) X(void, CompileShader, (GLuint)) \
    X(void, DeleteShader, (GLuint)) X(GLuint, CreateProgram, ()) X(void, AttachShader, (GLuint, GLuint)) X(void, LinkProgram, (GLuint)) \
    X(void, GetProgramiv, (GLuint, GLenum, GLint*)) X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, char*)) X(void, DeleteProgram, (GLuint)) \
    X(void, UseProgram, (GLuint)) X(GLint, GetUniformLocation, (GLuint, const char*)) X(GLint, GetAttribLocation, (GLuint, const char*)) X(void, Uniform1i, (GLint, GLint)) X(void, Uniform1f, (GLint, GLfloat)) \
    X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*)) X(void, Uniform2f, (GLint, GLfloat, GLfloat)) X(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void, ActiveTexture, (GLenum)) X(void, GenFramebuffers, (GLsizei, GLuint*)) X(void, DeleteFramebuffers, (GLsizei, const GLuint*)) \
    X(void, BindFramebuffer, (GLenum, GLuint)) X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) X(GLenum, CheckFramebufferStatus, (GLenum))
#define X(R, name, arguments) inline R(APIENTRY* name) arguments = nullptr;
GL_FUNCTIONS(X)
#undef X
inline bool load() { // with OpenGL running, so not before the first frame
    bool all = true;
#define X(R, name, arguments) name = reinterpret_cast<decltype(name)>(wglGetProcAddress("gl" #name)); all = all && name;
    GL_FUNCTIONS(X)
#undef X
    return all;
}
// 0 when the text is wrong; what the driver says about it goes to `why`
inline GLuint program(const char* vertex, const char* fragment, char* why, int room) {
    const GLuint p = CreateProgram();
    for (const auto& [kind, text] : {std::pair{0x8B31u, vertex}, std::pair{0x8B30u, fragment}}) {
        const GLuint s = CreateShader(kind);
        ShaderSource(s, 1, &text, nullptr);
        CompileShader(s);
        AttachShader(p, s);
        DeleteShader(s); // lives on inside the program
    }
    LinkProgram(p);
    GLint ok = 0;
    GetProgramiv(p, 0x8B82, &ok);
    if (ok) return p;
    GetProgramInfoLog(p, room, nullptr, why);
    DeleteProgram(p);
    return 0;
}
}
