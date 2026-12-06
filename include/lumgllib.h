#ifndef LUMGLLIB_H
#define LUMGLLIB_H
#include "lumrdlib.h"

#if defined(LUMGLLIB_AVAILABLE) && LUMGLLIB_AVAILABLE && CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_64BIT
#ifdef __cplusplus
extern "C" {
#endif

#define LUMGLLIB_SAMPLE_COUNT ((CATALYST_NUINT) 24)

#define LUMGLLIB_DIAGNOSTIC_PROC_GET_INTEGER 1
#define LUMGLLIB_DIAGNOSTIC_PROC_ENABLE 2
#define LUMGLLIB_DIAGNOSTIC_PROC_CHECK_FRAMEBUFFER_STATUS 3
#define LUMGLLIB_DIAGNOSTIC_PROC_DEBUG_MESSAGE_CALLBACK 4
#define LUMGLLIB_DIAGNOSTIC_PROC_DEBUG_MESSAGE_CALLBACK_ARB 6
#define LUMGLLIB_DIAGNOSTIC_PROC_DISABLE 8
#define LUMGLLIB_DIAGNOSTIC_EXTENSION_KHR_DEBUG 1
#define LUMGLLIB_DIAGNOSTIC_EXTENSION_ARB_DEBUG_OUTPUT 2
#define LUMGLLIB_DIAGNOSTIC_EXTENSION_ARB_FRAMEBUFFER_OBJECT 3
#define LUMGLLIB_FRAMEBUFFER_COMPLETE ((CATALYST_UINT) 0x8CD5)

/** Represents a native OpenGL procedure obtained by diagnostic selector. */
typedef void (*LUMGLLIB_DIAGNOSTIC_PROC)(void);

/** Resolves a selected procedure from the current context. */
typedef LUMGLLIB_DIAGNOSTIC_PROC (*LUMGLLIB_DIAGNOSTIC_RESOLVE)(void* context, CATALYST_BYTE selector);

/** Reports whether the current context advertises a selected extension. */
typedef CATALYST_BOOL (*LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION)(void* context, CATALYST_BYTE selector);

/** Supplies optional known core version and a caller-selected OpenGL lookup implementation. */
typedef struct LUMGLLIB_DIAGNOSTIC_PROVIDER {
    void* context;
    LUMGLLIB_DIAGNOSTIC_RESOLVE get_proc;
    LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION has_extension;
    CATALYST_UINT major_version;
    CATALYST_UINT minor_version;
} LUMGLLIB_DIAGNOSTIC_PROVIDER;

/** Receives native numeric debug details and a message borrowed only for the call. */
typedef void (*LUMGLLIB_DIAGNOSTIC_SINK)(void* context, CATALYST_UINT source, CATALYST_UINT type, CATALYST_UINT id, CATALYST_UINT severity, const CATALYST_BYTE* message, CATALYST_NUINT length);

/** Holds a caller-owned diagnostic session for one current OpenGL context. */
typedef struct LUMGLLIB_DIAGNOSTICS {
    LUMGLLIB_DIAGNOSTIC_PROC framebuffer_proc;
    LUMGLLIB_DIAGNOSTIC_PROC callback_proc;
    LUMGLLIB_DIAGNOSTIC_SINK sink;
    void* sink_context;
    LUMGLLIB_DIAGNOSTIC_PROC disable_proc;
    CATALYST_BOOL restore_output;
    CATALYST_BOOL restore_synchronous;
} LUMGLLIB_DIAGNOSTICS;

/** Start optional diagnostics for the current context and report whether messages are active. */
CATALYST_BOOL lumgl_diagnostics_start(LUMGLLIB_DIAGNOSTICS* session, const LUMGLLIB_DIAGNOSTIC_PROVIDER* provider, LUMGLLIB_DIAGNOSTIC_SINK sink, void* sink_context);

/** Return the current draw framebuffer's native completeness status, or zero if unavailable. */
CATALYST_UINT lumgl_diagnostics_get_framebuffer_status(const LUMGLLIB_DIAGNOSTICS* session);

/** Stop diagnostics on their original current context and release the borrowed sink. */
void lumgl_diagnostics_stop(LUMGLLIB_DIAGNOSTICS* session);

/** Supplies the synchronous GL surface operations for a borrowed presentation target. */
typedef struct LUMGLLIB_SURFACE {
    void* context;
    CATALYST_RESULT (*make_current)(void* context);
    CATALYST_RESULT (*get_framebuffer_size)(void* context, CATALYST_UINT* width, CATALYST_UINT* height);
    CATALYST_RESULT (*present)(void* context);
    CATALYST_RESULT (*set_vsync)(void* context, CATALYST_BOOL enabled);
    CATALYST_RESULT (*get_time)(void* context, CATALYST_ULONG* ticks, CATALYST_ULONG* frequency);
} LUMGLLIB_SURFACE;

/** Receives a frame's framebuffer size at an optional render stage. */
typedef CATALYST_RESULT (*LUMGLLIB_FRAME_CALLBACK)(void* context, CATALYST_UINT width, CATALYST_UINT height);

/** Binds a layer's draw operation to its borrowed context. */
typedef struct LUMGLLIB_LAYER {
    void* context;
    LUMGLLIB_FRAME_CALLBACK draw;
} LUMGLLIB_LAYER;

/** Receives the original draw result for a failed layer, or a Lumen diagnostic for its GL error. */
typedef void (*LUMGLLIB_LAYER_ERROR)(void* context, const LUMGLLIB_LAYER* layer, CATALYST_RESULT result);

/** Describes optional frame hooks and their borrowed context. */
typedef struct LUMGLLIB_CALLBACKS {
    void* context;
    LUMGLLIB_FRAME_CALLBACK frame_start;
    LUMGLLIB_FRAME_CALLBACK draw_layers;
    LUMGLLIB_FRAME_CALLBACK first_present;
    LUMGLLIB_FRAME_CALLBACK frame_end;
} LUMGLLIB_CALLBACKS;

/** Stores a caller-owned, single-context OpenGL renderer without owning any surface or GL resources. */
typedef struct LUMGLLIB_RENDERER {
    LUMGLLIB_SURFACE surface;
    LUMGLLIB_CALLBACKS callbacks;
    LUMGLLIB_LAYER* layers;
    CATALYST_NUINT layer_capacity;
    CATALYST_NUINT layer_count;
    LUMGLLIB_LAYER_ERROR layer_error;
    void* layer_error_context;
    CATALYST_UINT width;
    CATALYST_UINT height;
    CATALYST_UINT target_fps;
    CATALYST_BOOL viewport_set;
    CATALYST_BOOL presented;
    CATALYST_BOOL vsync_requested;
    CATALYST_BOOL vsync_enabled;
    CATALYST_ULONG last_tick;
    CATALYST_ULONG tick_frequency;
    CATALYST_ULONG elapsed_ticks;
    CATALYST_ULONG wait_ticks;
    CATALYST_ULONG samples[LUMGLLIB_SAMPLE_COUNT];
    CATALYST_NUINT sample_count;
    CATALYST_NUINT next_sample;
#if CATALYST_SUPPORTS_DOUBLE
    CATALYST_BOOL average_timing_enabled;
    CATALYST_BYTE average_frame_count;
    CATALYST_DOUBLE average_ticks;
#endif
} LUMGLLIB_RENDERER;

/** Initialize a renderer with an optional surface supplied by the caller. */
void lumgl_renderer_init(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface, const LUMGLLIB_CALLBACKS* callbacks);

/** Replace or detach the renderer's borrowed surface on its rendering thread. */
CATALYST_RESULT lumgl_renderer_set_surface(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface);

/** Bind fresh caller-owned layer storage and an optional diagnostic callback. */
void lumgl_renderer_reserve_layers(LUMGLLIB_RENDERER* renderer, LUMGLLIB_LAYER* storage, CATALYST_NUINT capacity, LUMGLLIB_LAYER_ERROR on_error, void* error_context);

/** Register a borrowed layer at the end of the rendering order. */
CATALYST_RESULT lumgl_renderer_register_layer(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_LAYER* layer);

/** Remove a matching layer without changing the order of the remaining layers. */
CATALYST_BOOL lumgl_renderer_unregister_layer(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_LAYER* layer);

/** Clear the current framebuffer using the borrowed LUMRDLIB_PIXEL supplied as context. */
CATALYST_RESULT lumgl_layer_draw_clear_color(void* context, CATALYST_UINT width, CATALYST_UINT height);

/** Set the requested vertical synchronization mode. */
CATALYST_RESULT lumgl_renderer_set_vsync(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled);

/** Set a software frame cap in whole frames per second, or zero for uncapped rendering. */
CATALYST_RESULT lumgl_renderer_set_target_fps(LUMGLLIB_RENDERER* renderer, CATALYST_UINT frames_per_second);

/** Return the measured frame rate over recent presented frame intervals, or zero if unavailable. */
CATALYST_UINT lumgl_renderer_get_measured_fps(const LUMGLLIB_RENDERER* renderer);

#if CATALYST_SUPPORTS_DOUBLE
/** Enable or disable exponentially smoothed presentation timing on the render thread. */
void lumgl_renderer_set_average_timing(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled);

/** Write the smoothed presentation interval in ticks and its frequency, or two zeroes before a timed interval. */
void lumgl_renderer_get_average_timing(const LUMGLLIB_RENDERER* renderer, CATALYST_DOUBLE* average_ticks, CATALYST_ULONG* frequency);
#endif

/** Clear, draw, and present one frame if the current surface and cadence permit. */
CATALYST_RESULT lumgl_renderer_step(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color);

/** Render and present one frame without waiting for the current software cadence. */
CATALYST_RESULT lumgl_renderer_render(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color);

/** Clear color and optionally depth, then present without drawing registered layers. */
CATALYST_RESULT lumgl_renderer_clear(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color, CATALYST_BOOL depth);

#ifdef __cplusplus
}
#endif
#endif
#endif
