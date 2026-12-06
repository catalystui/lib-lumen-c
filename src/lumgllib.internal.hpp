#ifndef LUMGLLIB_INTERNAL_HPP
#define LUMGLLIB_INTERNAL_HPP
#include "lumgllib.hpp"

namespace catalyst {

/* These are the platform-independent OpenGL error tokens, not Catalyst Result bytes. */
enum {
    OPENGL_ERROR_NONE = 0,
    OPENGL_ERROR_INVALID_ENUM = 0x0500,
    OPENGL_ERROR_INVALID_VALUE = 0x0501,
    OPENGL_ERROR_INVALID_OPERATION = 0x0502,
    OPENGL_ERROR_OUT_OF_MEMORY = 0x0505,
    OPENGL_ERROR_INVALID_FRAMEBUFFER_OPERATION = 0x0506,
    OPENGL_ERROR_CONTEXT_LOST = 0x0507
};

void lumgl_native_set_viewport(UINT width, UINT height);
void lumgl_native_clear(RENDER_PIXEL color, BOOL depth);
UINT lumgl_native_get_error();

}
#endif
