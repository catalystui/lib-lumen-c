#ifndef LUMGLLIB_HPP
#define LUMGLLIB_HPP
#include "catalyst.hpp"
#include "lumrdlib.hpp"
#include "lumgllib.h"

#if defined(LUMGLLIB_AVAILABLE) && LUMGLLIB_AVAILABLE && CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_64BIT
namespace catalyst {

/** Supplies the synchronous GL surface operations for a borrowed presentation target. */
typedef ::LUMGLLIB_SURFACE OPENGL_SURFACE;

/** Receives a frame's framebuffer size at an optional render stage. */
typedef ::LUMGLLIB_FRAME_CALLBACK OPENGL_FRAME_CALLBACK;

/** Describes optional frame hooks and their borrowed context. */
typedef ::LUMGLLIB_CALLBACKS OPENGL_CALLBACKS;

/** Stores a caller-owned renderer without owning any surface or GL resources. */
typedef ::LUMGLLIB_RENDERER OPENGL_RENDERER;

/** Initialize a renderer bound to a surface supplied by the caller. */
inline void gl_renderer_init(OPENGL_RENDERER* renderer, const OPENGL_SURFACE* surface, const OPENGL_CALLBACKS* callbacks) {
    ::lumgl_renderer_init(renderer, surface, callbacks);
}

/** Request that the bound surface enable or disable vertical synchronization. */
inline RESULT gl_renderer_set_vsync(OPENGL_RENDERER* renderer, BOOL enabled) {
    return ::lumgl_renderer_set_vsync(renderer, enabled);
}

/** Set a software frame cap in whole frames per second, or zero for uncapped rendering. */
inline RESULT gl_renderer_set_target_fps(OPENGL_RENDERER* renderer, UINT frames_per_second) {
    return ::lumgl_renderer_set_target_fps(renderer, frames_per_second);
}

/** Return the measured frame rate over recent presented frame intervals, or zero if unavailable. */
inline UINT gl_renderer_get_measured_fps(const OPENGL_RENDERER* renderer) {
    return ::lumgl_renderer_get_measured_fps(renderer);
}

/** Clear, draw, and present one frame if the current surface and cadence permit. */
inline RESULT gl_renderer_step(OPENGL_RENDERER* renderer, RENDER_PIXEL color) {
    return ::lumgl_renderer_step(renderer, color);
}

}
#endif
#endif
