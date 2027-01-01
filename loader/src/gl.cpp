#include "gl.h"

namespace mxb::gl {
void(APIENTRY* UseProgram)(GLuint);
void(APIENTRY* ActiveTexture)(GLenum);
void(APIENTRY* ClientActiveTexture)(GLenum);
void(APIENTRY* BindBuffer)(GLenum, GLuint);
void(APIENTRY* BindFramebuffer)(GLenum, GLuint);

namespace {
constexpr GLenum ARRAY_BINDING = 0x8894, ELEMENT_BINDING = 0x8895, CURRENT_PROGRAM = 0x8B8D, ACTIVE_TEXTURE = 0x84E0,
                 CLIENT_ACTIVE_TEXTURE = 0x84E1, FRAMEBUFFER_BINDING = 0x8CA6, VERTEX_PROGRAM = 0x8620, FRAGMENT_PROGRAM = 0x8804,
                 TEXTURE_CUBE = 0x8513;
template <class F> void load(F& f, const char* name) { f = reinterpret_cast<F>(wglGetProcAddress(name)); }
}

bool ready() {
    if (!wglGetCurrentContext()) return false;
    static bool loaded = false;
    if (loaded) return true;
    load(UseProgram, "glUseProgram");
    load(ActiveTexture, "glActiveTexture");
    load(ClientActiveTexture, "glClientActiveTexture");
    load(BindBuffer, "glBindBuffer");
    load(BindFramebuffer, "glBindFramebuffer");
    return loaded = true;
}

Guard::Guard(bool window) : window_(window) {
    ready();
    if (UseProgram) { glGetIntegerv(CURRENT_PROGRAM, &program_); UseProgram(0); }
    if (ActiveTexture) glGetIntegerv(ACTIVE_TEXTURE, &texture_);
    if (ClientActiveTexture) glGetIntegerv(CLIENT_ACTIVE_TEXTURE, &client_texture_);
    if (BindBuffer) {
        glGetIntegerv(ARRAY_BINDING, &array_); glGetIntegerv(ELEMENT_BINDING, &element_);
        BindBuffer(ARRAY_BUFFER, 0); BindBuffer(ELEMENT_BUFFER, 0);
    }
    if (BindFramebuffer && window) { glGetIntegerv(FRAMEBUFFER_BINDING, &framebuffer_); BindFramebuffer(FRAMEBUFFER, 0); }
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
    glGetDoublev(GL_PROJECTION_MATRIX, projection_); // not pushed: that stack may be only two deep
    glGetDoublev(GL_MODELVIEW_MATRIX, model_);
    for (int unit = 7; unit >= 0; --unit) { // ends on unit 0
        if (ActiveTexture) ActiveTexture(TEXTURE0 + unit); else if (unit) continue;
        glDisable(GL_TEXTURE_2D);
        glDisable(TEXTURE_CUBE);
        glDisable(GL_TEXTURE_GEN_S); glDisable(GL_TEXTURE_GEN_T); glDisable(GL_TEXTURE_GEN_R); glDisable(GL_TEXTURE_GEN_Q);
        if (ClientActiveTexture) { ClientActiveTexture(TEXTURE0 + unit); glDisableClientState(GL_TEXTURE_COORD_ARRAY); }
    }
    glDisable(VERTEX_PROGRAM);
    glDisable(FRAGMENT_PROGRAM);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    while (glGetError() != GL_NO_ERROR) {} // the names above may not exist on every driver
}
Guard::~Guard() {
    glMatrixMode(GL_PROJECTION); glLoadMatrixd(projection_);
    glMatrixMode(GL_MODELVIEW); glLoadMatrixd(model_);
    glPopClientAttrib();
    glPopAttrib();
    if (BindFramebuffer && window_) BindFramebuffer(FRAMEBUFFER, framebuffer_);
    if (BindBuffer) { BindBuffer(ARRAY_BUFFER, array_); BindBuffer(ELEMENT_BUFFER, element_); }
    if (ClientActiveTexture) ClientActiveTexture(client_texture_);
    if (ActiveTexture) ActiveTexture(texture_);
    if (UseProgram) UseProgram(program_);
}
}
