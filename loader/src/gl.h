#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <cstdint>

// OpenGL beyond version 1.1, and a way to draw or upload without disturbing the game.
namespace mxb::gl {
inline constexpr GLenum ARRAY_BUFFER = 0x8892, ELEMENT_BUFFER = 0x8893, FRAMEBUFFER = 0x8D40, TEXTURE0 = 0x84C0;
bool ready(); // false without a current context

extern void(APIENTRY* UseProgram)(GLuint);
extern void(APIENTRY* ActiveTexture)(GLenum);
extern void(APIENTRY* ClientActiveTexture)(GLenum);
extern void(APIENTRY* BindBuffer)(GLenum, GLuint);
extern void(APIENTRY* BindFramebuffer)(GLenum, GLuint);

// The game leaves its own shaders, buffers and texture units bound. While one of these exists, plain
// OpenGL 1.1 drawing works; afterwards everything is as it was.
class Guard {
public:
    explicit Guard(bool window); // window: draw on the window itself, not on what the game was drawing on
    ~Guard();
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
private:
    GLint program_ = 0, texture_ = TEXTURE0, client_texture_ = TEXTURE0, array_ = 0, element_ = 0, framebuffer_ = 0;
    GLdouble projection_[16]{}, model_[16]{};
    bool window_;
};
}
