#ifndef LUMGLLIB_HPP
#define LUMGLLIB_HPP
#include "catalyst.hpp"
#include "lumrdlib.hpp"
#include "lumgllib.h"

#if defined(LUMGLLIB_AVAILABLE) && LUMGLLIB_AVAILABLE && CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_64BIT
namespace catalyst {

/** Represents a native OpenGL procedure obtained by diagnostic selector. */
typedef ::LUMGLLIB_DIAGNOSTIC_PROC OPENGL_DIAGNOSTIC_PROC;

/** Resolves a selected procedure from the current context. */
typedef ::LUMGLLIB_DIAGNOSTIC_RESOLVE OPENGL_DIAGNOSTIC_RESOLVE;

/** Reports whether the current context advertises a selected extension. */
typedef ::LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION OPENGL_DIAGNOSTIC_HAS_EXTENSION;

/** Supplies known core version and a caller-selected OpenGL lookup implementation. */
typedef ::LUMGLLIB_DIAGNOSTIC_PROVIDER OPENGL_DIAGNOSTIC_PROVIDER;

/** Receives a bounded message and numeric details borrowed for the call. */
typedef ::LUMGLLIB_DIAGNOSTIC_SINK OPENGL_DIAGNOSTIC_SINK;

/** Holds a caller-owned diagnostic session for one current OpenGL context. */
typedef ::LUMGLLIB_DIAGNOSTICS OPENGL_DIAGNOSTICS;

/** Start optional diagnostics for the current context and report whether messages are active. */
inline BOOL gl_diagnostics_start(OPENGL_DIAGNOSTICS* session, const OPENGL_DIAGNOSTIC_PROVIDER* provider, OPENGL_DIAGNOSTIC_SINK sink, void* sink_context) {
    return ::lumgl_diagnostics_start(session, provider, sink, sink_context);
}

/** Return the current draw framebuffer's native completeness status, or zero if unavailable. */
inline UINT gl_diagnostics_get_framebuffer_status(const OPENGL_DIAGNOSTICS* session) {
    return ::lumgl_diagnostics_get_framebuffer_status(session);
}

/** Stop diagnostics on their original current context and release the borrowed sink. */
inline void gl_diagnostics_stop(OPENGL_DIAGNOSTICS* session) {
    ::lumgl_diagnostics_stop(session);
}

/** Supplies the synchronous GL surface operations for a borrowed presentation target. */
typedef ::LUMGLLIB_SURFACE OPENGL_SURFACE;

/** Receives a frame's framebuffer size at an optional render stage. */
typedef ::LUMGLLIB_FRAME_CALLBACK OPENGL_FRAME_CALLBACK;

/** Binds a layer's draw operation to its borrowed context. */
typedef ::LUMGLLIB_LAYER OPENGL_LAYER;

/** Receives the original draw result for a failed layer, or a Lumen diagnostic for its GL error. */
typedef ::LUMGLLIB_LAYER_ERROR OPENGL_LAYER_ERROR;

/** Describes optional frame hooks and their borrowed context. */
typedef ::LUMGLLIB_CALLBACKS OPENGL_CALLBACKS;

/** Stores a caller-owned renderer without owning any surface or GL resources. */
typedef ::LUMGLLIB_RENDERER OPENGL_RENDERER;

/** Initialize a renderer with an optional surface supplied by the caller. */
inline void gl_renderer_init(OPENGL_RENDERER* renderer, const OPENGL_SURFACE* surface, const OPENGL_CALLBACKS* callbacks) {
    ::lumgl_renderer_init(renderer, surface, callbacks);
}

/** Replace or detach the renderer's borrowed surface on its rendering thread. */
inline RESULT gl_renderer_set_surface(OPENGL_RENDERER* renderer, const OPENGL_SURFACE* surface) {
    return ::lumgl_renderer_set_surface(renderer, surface);
}

/** Bind fresh caller-owned layer storage and an optional diagnostic callback. */
inline void gl_renderer_reserve_layers(OPENGL_RENDERER* renderer, OPENGL_LAYER* storage, NUINT capacity, OPENGL_LAYER_ERROR on_error, void* error_context) {
    ::lumgl_renderer_reserve_layers(renderer, storage, capacity, on_error, error_context);
}

/** Register a borrowed layer at the end of the rendering order. */
inline RESULT gl_renderer_register_layer(OPENGL_RENDERER* renderer, const OPENGL_LAYER* layer) {
    return ::lumgl_renderer_register_layer(renderer, layer);
}

/** Remove a matching layer without changing the order of the remaining layers. */
inline BOOL gl_renderer_unregister_layer(OPENGL_RENDERER* renderer, const OPENGL_LAYER* layer) {
    return ::lumgl_renderer_unregister_layer(renderer, layer);
}

/** Clear the current framebuffer using the borrowed RENDER_PIXEL supplied as context. */
inline RESULT gl_layer_draw_clear_color(void* context, UINT width, UINT height) {
    return ::lumgl_layer_draw_clear_color(context, width, height);
}

/** Set the requested vertical synchronization mode. */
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

#if CATALYST_SUPPORTS_DOUBLE
/** Enable or disable exponentially smoothed presentation timing on the render thread. */
inline void gl_renderer_set_average_timing(OPENGL_RENDERER* renderer, BOOL enabled) {
    ::lumgl_renderer_set_average_timing(renderer, enabled);
}

/** Write the smoothed presentation interval in ticks and its frequency, or two zeroes before a timed interval. */
inline void gl_renderer_get_average_timing(const OPENGL_RENDERER* renderer, DOUBLE* average_ticks, ULONG* frequency) {
    ::lumgl_renderer_get_average_timing(renderer, average_ticks, frequency);
}
#endif

/** Clear, draw, and present one frame if the current surface and cadence permit. */
inline RESULT gl_renderer_step(OPENGL_RENDERER* renderer, RENDER_PIXEL color) {
    return ::lumgl_renderer_step(renderer, color);
}

/** Render and present one frame without waiting for the current software cadence. */
inline RESULT gl_renderer_render(OPENGL_RENDERER* renderer, RENDER_PIXEL color) {
    return ::lumgl_renderer_render(renderer, color);
}

/** Clear color and optionally depth, then present without drawing registered layers. */
inline RESULT gl_renderer_clear(OPENGL_RENDERER* renderer, RENDER_PIXEL color, BOOL depth) {
    return ::lumgl_renderer_clear(renderer, color, depth);
}

}
#endif
#endif
