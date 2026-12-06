#include "lumgllib.internal.hpp"
#ifndef GL_SILENCE_DEPRECATION
    #define GL_SILENCE_DEPRECATION 1
#endif
#include <OpenGL/gl.h>

namespace catalyst {

void lumgl_native_set_viewport(UINT width, UINT height) {
    glViewport(0, 0, (GLsizei) width, (GLsizei) height);
}

void lumgl_native_clear_color(RENDER_PIXEL color) {
    const GLfloat scale = 255.0f;
    glClearColor((GLfloat) color.red / scale, (GLfloat) color.green / scale, (GLfloat) color.blue / scale, (GLfloat) color.alpha / scale);
    glClear(GL_COLOR_BUFFER_BIT);
}

UINT lumgl_native_get_error() {
    return (UINT) glGetError();
}

}
