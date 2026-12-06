# LUMGLLIB API Reference

**Header (C):** `lumgllib.h`\
**Header (C++):** `lumgllib.hpp`\
**Namespace (C++):** `catalyst`\
**Library:** `lumgl`\
**Dependencies:** [CATALYST](https://github.com/catalystui/lib-core-c), [Lumen pixel type](../lumrdlib/index.md), desktop OpenGL

## Usage Notes

Build with `CATALYST_LUMEN_BUILD_OPENGL=ON` on Linux x64 and link `Catalyst::lumgllib_static` or `Catalyst::lumgllib_shared`. The selected target defines `LUMGLLIB_AVAILABLE=1`. The header also requires Core's 32- and 64-bit representations. The software pixel target is independent; enabling OpenGL does not change its behavior.

Keep the rendering context, thread, and window lifetime in the surface connector. Use one renderer per context. Keep its borrowed contexts alive and invoke it on the native owning thread; the renderer does not allocate, create native windows, own GL handles, or synchronize threads. The host drives repeated render steps and pumps native events. The frame owns a clear-only color buffer policy with optional externally supplied drawing.

Native GL error details are 1 (invalid enum), 2 (invalid value), 3 (invalid operation), 4 (out of memory), 5 (invalid framebuffer operation), or 0 (another GL error). A callback Result propagates its status and detail at the identified stage, except `ERROR_INVALID_ARGUMENT` becomes `ERROR_DEPENDENCY_FAILURE` with detail `0x81` to avoid misreporting the renderer's own argument index.

## Summary

- **Macros:** [`LUMGLLIB_AVAILABLE`](#lumgllib_available), [`LUMGLLIB_SAMPLE_COUNT`](#lumgllib_sample_count)
- **Types:** [`LUMGLLIB_SURFACE`](#lumgllib_surface), [`LUMGLLIB_FRAME_CALLBACK`](#lumgllib_frame_callback), [`LUMGLLIB_CALLBACKS`](#lumgllib_callbacks), [`LUMGLLIB_RENDERER`](#lumgllib_renderer)
- **Functions:** [`lumgl_renderer_init`](#lumgl_renderer_init), [`lumgl_renderer_set_vsync`](#lumgl_renderer_set_vsync), [`lumgl_renderer_set_target_fps`](#lumgl_renderer_set_target_fps), [`lumgl_renderer_get_measured_fps`](#lumgl_renderer_get_measured_fps), [`lumgl_renderer_step`](#lumgl_renderer_step)

## Macros

### LUMGLLIB_AVAILABLE

The build defines this to 1 for consumers of the optional renderer targets.

### LUMGLLIB_SAMPLE_COUNT

The maximum number of successful presentation intervals retained for measured cadence.

## Types

### LUMGLLIB_SURFACE

The application-owned bridge between an active render target and Lumen. Operations are synchronous on the same native context-owning thread. Callbacks report through a Core Result, must not throw across the C ABI, and must not reenter the renderer.

**Fields:**\
`context`: Opaque borrowed state passed unchanged to each operation.\
`make_current`: Required; bind this window's GL context. `SUCCESS` or `SUCCESS_NOOP` must mean that the correct context is current.\
`get_framebuffer_size`: Required; report current drawable pixel dimensions, not logical window units. Exact `SUCCESS` writes both outputs; zero extent is allowed.\
`present`: Required; swap or deliver the bound context's back buffer. Exact `SUCCESS` denotes a successful presentation.\
`set_vsync`: Required; request a swap interval for the current context. A successful request does not establish physical synchronization on every driver.\
`get_time`: Optional; exact `SUCCESS` writes a timer reading and a positive frequency in ticks per second. Keep the clock monotonic; a new frequency or backward reading resets the measured history after the next successful frame. Omit it if neither timing nor software pacing is required.

```c
typedef struct LUMGLLIB_SURFACE {
    void* context;
    CATALYST_RESULT (*make_current)(void* context);
    CATALYST_RESULT (*get_framebuffer_size)(void* context, CATALYST_UINT* width, CATALYST_UINT* height);
    CATALYST_RESULT (*present)(void* context);
    CATALYST_RESULT (*set_vsync)(void* context, CATALYST_BOOL enabled);
    CATALYST_RESULT (*get_time)(void* context, CATALYST_ULONG* ticks, CATALYST_ULONG* frequency);
} LUMGLLIB_SURFACE;
```

**C++:** `OPENGL_SURFACE`.

### LUMGLLIB_FRAME_CALLBACK

A render-stage hook. It receives its borrowed callback context and the current framebuffer width and height in pixels. It runs synchronously, must not throw across the C ABI, and must not release, replace, or switch the bound GL context or reenter the renderer. A hook must preserve Lumen's viewport, color write mask, selected draw buffer, and clear coverage.

```c
typedef CATALYST_RESULT (*LUMGLLIB_FRAME_CALLBACK)(void* context, CATALYST_UINT width, CATALYST_UINT height);
```

**C++:** `OPENGL_FRAME_CALLBACK`.

### LUMGLLIB_CALLBACKS

**Fields:**\
`context`: Borrowed state passed unchanged to hooks.\
`frame_start`: Optional hook after viewport setup and before the clear.\
`draw_layers`: Optional hook after clear and before buffer presentation. The caller can visit an already ordered Fabric frame here.\
`first_present`: Optional hook once, only after the first exact successful presentation. A failed hook is not retried.\
`frame_end`: Optional hook after a successful presentation and successful first-present hook if there was one.

```c
typedef struct LUMGLLIB_CALLBACKS {
    void* context;
    LUMGLLIB_FRAME_CALLBACK frame_start;
    LUMGLLIB_FRAME_CALLBACK draw_layers;
    LUMGLLIB_FRAME_CALLBACK first_present;
    LUMGLLIB_FRAME_CALLBACK frame_end;
} LUMGLLIB_CALLBACKS;
```

**C++:** `OPENGL_CALLBACKS`.

### LUMGLLIB_RENDERER

A non-owning, caller-stored renderer. Do not modify its public state directly after initialization.

**Fields:**\
`surface`, `callbacks`: Copies of the input dispatch tables and contexts.\
`width`, `height`, `viewport_set`: Last successfully applied viewport and whether it has been set.\
`target_fps`: Current optional software cap; zero is uncapped.\
`presented`: Whether the surface has reported exact success presenting at least once.\
`last_tick`, `tick_frequency`: Most recent timed frame's start and clock frequency, or zero frequency before any timed frame.\
`elapsed_ticks`: Most recent interval between successful frame starts, or zero before a usable interval.\
`wait_ticks`: Remaining timer ticks on a pacing no-op; zero otherwise.\
`samples`, `sample_count`, `next_sample`: Fixed-size interval history and ring state used for measured rate.

```c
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
```

**C++:** `OPENGL_RENDERER`.

## Functions

### lumgl_renderer_init

```c
void lumgl_renderer_init(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface, const LUMGLLIB_CALLBACKS* callbacks);
```

Copy the surface and hook tables, making the renderer uncapped and resetting viewport, first-frame, and timing state. The initialization makes no native calls and can replace a previous binding whose callbacks have finished. Lumen owns no resources requiring destruction.

**Parameters:**\
`renderer`: Writable object separate from the input tables.\
`surface`: Readable table with all required callbacks initialized.\
`callbacks`: Readable table with absent hooks set to null.

**C++:** `gl_renderer_init`.

### lumgl_renderer_set_vsync

```c
CATALYST_RESULT lumgl_renderer_set_vsync(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled);
```

Make the bound context current and request a swap interval. Software pacing is independent.

**Parameters:**\
`renderer`: Initialized renderer.\
`enabled`: Requested Catalyst boolean state.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS0101DD` | Bind operation's non-success status | Make context current | Callback detail |
| `0x8A010181` | `ERROR_DEPENDENCY_FAILURE` | Make context current | Callback's `ERROR_INVALID_ARGUMENT` code |
| `0xSS0102DD` | Swap operation's status | Set swap interval | Callback detail |
| `0x8A010281` | `ERROR_DEPENDENCY_FAILURE` | Set swap interval | Callback's `ERROR_INVALID_ARGUMENT` code |

**C++:** `gl_renderer_set_vsync`.

### lumgl_renderer_set_target_fps

```c
CATALYST_RESULT lumgl_renderer_set_target_fps(LUMGLLIB_RENDERER* renderer, CATALYST_UINT frames_per_second);
```

Set the maximum cadence using a ceiling number of timer ticks per frame. A nonzero cap requires a clock callback; zero removes the limit. The function does not wait or change VSync.

**Parameters:**\
`renderer`: Writable initialized renderer.\
`frames_per_second`: Maximum whole frames per second, or zero for uncapped.

**Context:** `0x02`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x86020100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Check for the required timing source | — |
| `0x01020200` | `SUCCESS_NOOP` | Cap already set | — |
| `0x00020300` | `SUCCESS` | Set cap | — |

**C++:** `gl_renderer_set_target_fps`.

### lumgl_renderer_get_measured_fps

```c
CATALYST_UINT lumgl_renderer_get_measured_fps(const LUMGLLIB_RENDERER* renderer);
```

Estimate frame cadence from up to 24 intervals among successfully presented frame starts. The mean interval and rate are rounded down to whole units. The rate saturates at the largest Catalyst unsigned 32-bit value, and zero means a usable interval is not available or less than one frame per second.

**Parameters:**\
`renderer`: Readable initialized renderer.

**C++:** `gl_renderer_get_measured_fps`.

### lumgl_renderer_step

```c
CATALYST_RESULT lumgl_renderer_step(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color);
```

Sample time if available. Return without binding or drawing when the software cap says the next frame is not due. If due, query drawable size; if either dimension is zero, return without binding or drawing. Bind the context, apply a changed viewport, call `frame_start`, clear the color buffer, call `draw_layers`, and present. On exact successful presentation, record timing, mark the first frame once, and run the applicable post-presentation hooks. Lumen does not process native events, wait, retry, or attempt to roll back pixels or presentation on failure. A warning or failure interrupts the remaining steps. The caller may read `wait_ticks` and `tick_frequency` to schedule the next step.

**Parameters:**\
`renderer`: Writable initialized renderer. The bound surface and contexts must still be live; call on the native owning thread.\
`color`: RGBA8 channel values used for the clear.

**Context:** `0x03`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0xSS0301DD` | Clock operation's non-success status | Read native clock | Callback detail |
| `0x82030200` | `ERROR_INVALID_STATE` | Validate clock frequency | — |
| `0x01030300` | `SUCCESS_NOOP` | Next frame not due | — |
| `0xSS0304DD` | Size operation's non-success status | Get framebuffer size | Callback detail |
| `0x01030500` | `SUCCESS_NOOP` | Framebuffer is empty | — |
| `0x90030600` | `ERROR_BUFFER_OVERFLOW` | Validate framebuffer extent for OpenGL | — |
| `0xSS0307DD` | Bind operation's non-success status | Make context current | Callback detail |
| `0x800308DD` | `ERROR` | Detect a pending OpenGL error immediately after binding | OpenGL error identifier |
| `0x800309DD` | `ERROR` | Apply viewport | OpenGL error identifier |
| `0xSS030ADD` | Start hook's warning, error, or fatal status | Start frame | Callback detail |
| `0x80030BDD` | `ERROR` | Clear the color buffer | OpenGL error identifier |
| `0xSS030CDD` | Draw hook's warning, error, or fatal status | Draw layers | Callback detail |
| `0x80030DDD` | `ERROR` | Check OpenGL after drawing layers | OpenGL error identifier |
| `0xSS030EDD` | Presentation operation's non-success status | Present the frame | Callback detail |
| `0xSS030FDD` | First hook's warning, error, or fatal status | Notify first presentation | Callback detail |
| `0xSS0310DD` | End hook's warning, error, or fatal status | End frame | Callback detail |
| `0x00031100` | `SUCCESS` | Frame presented and applicable hooks completed | — |

**C++:** `gl_renderer_step`.
