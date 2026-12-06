#ifndef LUMGLLIB_H
#define LUMGLLIB_H
#include "lumrdlib.h"

#if defined(LUMGLLIB_AVAILABLE) && LUMGLLIB_AVAILABLE && CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_64BIT
#ifdef __cplusplus
extern "C" {
#endif

#define LUMGLLIB_SAMPLE_COUNT ((CATALYST_NUINT) 24)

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
    CATALYST_UINT width;
    CATALYST_UINT height;
    CATALYST_UINT target_fps;
    CATALYST_BOOL viewport_set;
    CATALYST_BOOL presented;
    CATALYST_ULONG last_tick;
    CATALYST_ULONG tick_frequency;
    CATALYST_ULONG elapsed_ticks;
    CATALYST_ULONG wait_ticks;
    CATALYST_ULONG samples[LUMGLLIB_SAMPLE_COUNT];
    CATALYST_NUINT sample_count;
    CATALYST_NUINT next_sample;
} LUMGLLIB_RENDERER;

/** Initialize a renderer bound to a surface supplied by the caller. */
void lumgl_renderer_init(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface, const LUMGLLIB_CALLBACKS* callbacks);

/** Request that the bound surface enable or disable vertical synchronization. */
CATALYST_RESULT lumgl_renderer_set_vsync(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled);

/** Set a software frame cap in whole frames per second, or zero for uncapped rendering. */
CATALYST_RESULT lumgl_renderer_set_target_fps(LUMGLLIB_RENDERER* renderer, CATALYST_UINT frames_per_second);

/** Return the measured frame rate over recent presented frame intervals, or zero if unavailable. */
CATALYST_UINT lumgl_renderer_get_measured_fps(const LUMGLLIB_RENDERER* renderer);

/** Clear, draw, and present one frame if the current surface and cadence permit. */
CATALYST_RESULT lumgl_renderer_step(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color);

#ifdef __cplusplus
}
#endif
#endif
#endif
