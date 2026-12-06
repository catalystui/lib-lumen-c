# LUMGLLIB API Reference

**Header (C):** `lumgllib.h`\
**Header (C++):** `lumgllib.hpp`\
**Namespace (C++):** `catalyst`\
**Library:** `lumgl`\
**Dependencies:** [CATALYST](https://github.com/catalystui/lib-core-c), [Lumen pixel type](../lumrdlib/index.md), desktop OpenGL

## Usage Notes

Build with `CATALYST_LUMEN_BUILD_OPENGL=ON` on Linux x64 and macOS arm64 and link `Catalyst::lumgllib_static` or `Catalyst::lumgllib_shared`. The selected target defines `LUMGLLIB_AVAILABLE=1`. The header also requires Core's 32- and 64-bit representations. The software pixel target is independent; enabling OpenGL does not change its behavior. macOS uses the deprecated system OpenGL framework from the Apple SDK. No XQuartz or external OpenGL package is required on macOS.

Keep the rendering context, thread, and window lifetime in the surface connector. Keep a renderer on its owning render thread when replacing a target; a surface always owns the actual context. Keep its borrowed contexts alive and invoke it on the native owning thread; the renderer does not allocate, create native windows, own GL handles, or synchronize threads. The host drives repeated render steps and pumps native events. The frame clears its color buffer before optional externally supplied drawing. Install a bounded layer registry to draw layers in registration order after the legacy aggregate draw hook.

Native GL error details are 1 (invalid enum), 2 (invalid value), 3 (invalid operation), 4 (out of memory), 5 (invalid framebuffer operation), 6 (context lost), or 0 (another GL error). A callback Result propagates its status and detail at the identified stage, except `ERROR_INVALID_ARGUMENT` becomes `ERROR_DEPENDENCY_FAILURE` with detail `0x81` to avoid misreporting the renderer's own argument index.

Driver diagnostics are optional and independent of existing renderer error reporting. Bind the context before starting a diagnostic session. Stop the session while the original context is current, before unbinding, replacing, or destroying that context. Never reuse one active session for two contexts. Lumen does not request a debug window or automatically write, copy, or decode driver messages.

## Summary

- **Macros:** [`LUMGLLIB_AVAILABLE`](#lumgllib_available), [`LUMGLLIB_SAMPLE_COUNT`](#lumgllib_sample_count), [diagnostic selectors](#diagnostic-selectors)
- **Types:** [`LUMGLLIB_DIAGNOSTIC_PROC`](#lumgllib_diagnostic_proc), [`LUMGLLIB_DIAGNOSTIC_RESOLVE`](#lumgllib_diagnostic_resolve), [`LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION`](#lumgllib_diagnostic_has_extension), [`LUMGLLIB_DIAGNOSTIC_PROVIDER`](#lumgllib_diagnostic_provider), [`LUMGLLIB_DIAGNOSTIC_SINK`](#lumgllib_diagnostic_sink), [`LUMGLLIB_DIAGNOSTICS`](#lumgllib_diagnostics), [`LUMGLLIB_SURFACE`](#lumgllib_surface), [`LUMGLLIB_FRAME_CALLBACK`](#lumgllib_frame_callback), [`LUMGLLIB_LAYER`](#lumgllib_layer), [`LUMGLLIB_LAYER_ERROR`](#lumgllib_layer_error), [`LUMGLLIB_CALLBACKS`](#lumgllib_callbacks), [`LUMGLLIB_RENDERER`](#lumgllib_renderer)
- **Functions:** [`lumgl_diagnostics_start`](#lumgl_diagnostics_start), [`lumgl_diagnostics_get_framebuffer_status`](#lumgl_diagnostics_get_framebuffer_status), [`lumgl_diagnostics_stop`](#lumgl_diagnostics_stop), [`lumgl_renderer_init`](#lumgl_renderer_init), [`lumgl_renderer_set_surface`](#lumgl_renderer_set_surface), [`lumgl_renderer_reserve_layers`](#lumgl_renderer_reserve_layers), [`lumgl_renderer_register_layer`](#lumgl_renderer_register_layer), [`lumgl_renderer_unregister_layer`](#lumgl_renderer_unregister_layer), [`lumgl_layer_draw_clear_color`](#lumgl_layer_draw_clear_color), [`lumgl_renderer_set_vsync`](#lumgl_renderer_set_vsync), [`lumgl_renderer_set_target_fps`](#lumgl_renderer_set_target_fps), [`lumgl_renderer_get_measured_fps`](#lumgl_renderer_get_measured_fps), [`lumgl_renderer_set_average_timing`](#lumgl_renderer_set_average_timing), [`lumgl_renderer_get_average_timing`](#lumgl_renderer_get_average_timing), [`lumgl_renderer_step`](#lumgl_renderer_step), [`lumgl_renderer_render`](#lumgl_renderer_render), [`lumgl_renderer_clear`](#lumgl_renderer_clear)

## Macros

### LUMGLLIB_AVAILABLE

The build defines this to 1 for consumers of the optional renderer targets.

### LUMGLLIB_SAMPLE_COUNT

The maximum number of successful presentation intervals retained for measured cadence.

### Diagnostic selectors

Backend providers map the numeric procedure and extension selectors to the corresponding driver operations. An unsupported procedure resolves to null. A procedure address alone does not establish feature support.

| Procedure selector | Value | OpenGL operation |
| --- | ---: | --- |
| `LUMGLLIB_DIAGNOSTIC_PROC_GET_INTEGER` | 1 | `glGetIntegerv` |
| `LUMGLLIB_DIAGNOSTIC_PROC_ENABLE` | 2 | `glEnable` |
| `LUMGLLIB_DIAGNOSTIC_PROC_CHECK_FRAMEBUFFER_STATUS` | 3 | `glCheckFramebufferStatus` |
| `LUMGLLIB_DIAGNOSTIC_PROC_DEBUG_MESSAGE_CALLBACK` | 4 | `glDebugMessageCallback` |
| `LUMGLLIB_DIAGNOSTIC_PROC_DEBUG_MESSAGE_CALLBACK_ARB` | 6 | `glDebugMessageCallbackARB` |
| `LUMGLLIB_DIAGNOSTIC_PROC_DISABLE` | 8 | `glDisable` |

| Extension selector | Value | Desktop OpenGL extension |
| --- | ---: | --- |
| `LUMGLLIB_DIAGNOSTIC_EXTENSION_KHR_DEBUG` | 1 | `GL_KHR_debug` |
| `LUMGLLIB_DIAGNOSTIC_EXTENSION_ARB_DEBUG_OUTPUT` | 2 | `GL_ARB_debug_output` |
| `LUMGLLIB_DIAGNOSTIC_EXTENSION_ARB_FRAMEBUFFER_OBJECT` | 3 | `GL_ARB_framebuffer_object` |

`LUMGLLIB_FRAMEBUFFER_COMPLETE` is the native completeness token `0x8CD5`.

## Types

### LUMGLLIB_DIAGNOSTIC_PROC

A native procedure pointer; Lumen invokes it only using the signature associated with the corresponding selector.

```c
typedef void (*LUMGLLIB_DIAGNOSTIC_PROC)(void);
```

**C++:** `OPENGL_DIAGNOSTIC_PROC`.

### LUMGLLIB_DIAGNOSTIC_RESOLVE

Returns a native procedure for the selected operation in the current context, or null when unavailable. Do not change the bound context or consume the OpenGL error queue during lookup.

```c
typedef LUMGLLIB_DIAGNOSTIC_PROC (*LUMGLLIB_DIAGNOSTIC_RESOLVE)(void* context, CATALYST_BYTE selector);
```

**C++:** `OPENGL_DIAGNOSTIC_RESOLVE`.

### LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION

Returns true only when the current context advertises the selected extension. Do not change the bound context or consume the OpenGL error queue during lookup.

```c
typedef CATALYST_BOOL (*LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION)(void* context, CATALYST_BYTE selector);
```

**C++:** `OPENGL_DIAGNOSTIC_HAS_EXTENSION`.

### LUMGLLIB_DIAGNOSTIC_PROVIDER

Caller-selected adapter for a current desktop OpenGL context.

```c
typedef struct LUMGLLIB_DIAGNOSTIC_PROVIDER {
    void* context;
    LUMGLLIB_DIAGNOSTIC_RESOLVE get_proc;
    LUMGLLIB_DIAGNOSTIC_HAS_EXTENSION has_extension;
    CATALYST_UINT major_version;
    CATALYST_UINT minor_version;
} LUMGLLIB_DIAGNOSTIC_PROVIDER;
```

**Fields:**  
`context`: Borrowed by the lookup callbacks during start only.  
`get_proc`: Required; returns the specified native function or null.  
`has_extension`: Optional; null means no extensions are known.  
`major_version`, `minor_version`: The actual core version if already known by the caller (for example, 4 and 3); set both to zero when unknown. Do not supply a requested version as if it were a verified context version.

**C++:** `OPENGL_DIAGNOSTIC_PROVIDER`.

### LUMGLLIB_DIAGNOSTIC_SINK

A synchronous callback for native numeric source, type, driver ID, and severity. Message bytes may be empty and are valid only during the callback; the length is a byte extent, excludes the terminator, and does not imply Unicode validity. Do not use string APIs that ignore the extent. Do not change GL state, reenter Lumen or the connector, invoke OpenGL, or throw across the C ABI.

```c
typedef void (*LUMGLLIB_DIAGNOSTIC_SINK)(void* context, CATALYST_UINT source, CATALYST_UINT type, CATALYST_UINT id, CATALYST_UINT severity, const CATALYST_BYTE* message, CATALYST_NUINT length);
```

**C++:** `OPENGL_DIAGNOSTIC_SINK`.

### LUMGLLIB_DIAGNOSTICS

Caller-owned noncopyable-in-use session storage. The fields record resolved procedures, switches to restore, and borrowed sink state; only Lumen reads or writes them. Keep the storage at a stable address from start until stop.

```c
typedef struct LUMGLLIB_DIAGNOSTICS {
    LUMGLLIB_DIAGNOSTIC_PROC framebuffer_proc;
    LUMGLLIB_DIAGNOSTIC_PROC callback_proc;
    LUMGLLIB_DIAGNOSTIC_SINK sink;
    void* sink_context;
    LUMGLLIB_DIAGNOSTIC_PROC disable_proc;
    CATALYST_BOOL restore_output;
    CATALYST_BOOL restore_synchronous;
} LUMGLLIB_DIAGNOSTICS;
```

**C++:** `OPENGL_DIAGNOSTICS`.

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

### LUMGLLIB_LAYER

A draw operation and its borrowed state. The pair identifies a registered layer; one draw function can be registered with different contexts.

```c
typedef struct LUMGLLIB_LAYER {
    void* context;
    LUMGLLIB_FRAME_CALLBACK draw;
} LUMGLLIB_LAYER;
```

**Fields:**\
`context`: Borrowed value passed unchanged to the draw operation.\
`draw`: Non-null synchronous draw operation. Follow the frame callback's rules, including preserving shared GL state for later layers even after a warning or error.

**C++:** `OPENGL_LAYER`.

### LUMGLLIB_LAYER_ERROR

A synchronous observer receiving the original non-success draw Result or the renderer's diagnostic for a GL error detected after a draw. Do not retain the borrowed layer pointer, change GL state, modify the registry, or throw across the C ABI.

```c
typedef void (*LUMGLLIB_LAYER_ERROR)(void* context, const LUMGLLIB_LAYER* layer, CATALYST_RESULT result);
```

**C++:** `OPENGL_LAYER_ERROR`.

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
`layers`, `layer_capacity`, `layer_count`: Borrowed registry storage, accessible elements, and registered elements.\
`layer_error`, `layer_error_context`: Optional diagnostic observer and its borrowed context.\
`width`, `height`, `viewport_set`: Last successfully applied viewport and whether it has been set.\
`target_fps`: Current optional software cap; zero is uncapped.\
`presented`: Whether the current surface has reported an exact successful presentation.\
`vsync_requested`, `vsync_enabled`: Whether to apply a caller-selected swap interval when binding a replacement, and its requested value.\
`last_tick`, `tick_frequency`: Most recent timed frame's start and clock frequency, or zero frequency before any timed frame.\
`elapsed_ticks`: Most recent interval between successful frame starts, or zero before a usable interval.\
`wait_ticks`: Remaining timer ticks on a pacing no-op; zero otherwise.\
`samples`, `sample_count`, `next_sample`: Fixed-size interval history and ring state used for measured rate.\
`average_timing_enabled`, `average_frame_count`, `average_ticks`: Optional timing switch, count capped at two timed presentations, and smoothed tick interval.

```c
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
```

**C++:** `OPENGL_RENDERER`.

## Functions

### lumgl_diagnostics_start

```c
CATALYST_BOOL lumgl_diagnostics_start(LUMGLLIB_DIAGNOSTICS* session, const LUMGLLIB_DIAGNOSTIC_PROVIDER* provider, LUMGLLIB_DIAGNOSTIC_SINK sink, void* sink_context);
```

Initializes a diagnostic session for the current desktop context. Framebuffer completeness is available with known core OpenGL 3.0 or newer or advertised ARB framebuffer support and a resolved procedure. Driver messages prefer known core OpenGL 4.3 or newer or advertised KHR debug support, then the advertised ARB callback if the preferred procedure is unavailable. Lumen requires synchronous delivery and, when core/KHR debug support is present, the debug-output switch. If either required switch is off, Lumen enables only the missing switches after resolving both `glEnable` and `glDisable`. If either procedure is absent, Lumen can still register a callback when the required switches are already on. Lumen does not change message filters or consume the caller's GL error queue. The normal renderer continues checking `glGetError`.

**Parameters:**  
`session`: Writable storage that is not active; the session must remain at the same address until stopped.  
`provider`: Required current-context lookup adapter; the resolved procedures must remain valid for this context while the session is active. No ownership is transferred.  
`sink`: Optional callback. Null requests only the framebuffer capability. The caller must reserve the context's debug callback slot for this session and keep output and synchronous settings unchanged until stop.  
`sink_context`: Borrowed callback context; retain it until stop returns.

**Returns:** True when the driver message callback was registered. False is normal when unsupported, disabled, or omitted; framebuffer queries remain independent and the session is still initialized.

**C++:** `gl_diagnostics_start`.

### lumgl_diagnostics_get_framebuffer_status

```c
CATALYST_UINT lumgl_diagnostics_get_framebuffer_status(const LUMGLLIB_DIAGNOSTICS* session);
```

Queries the current draw framebuffer via `glCheckFramebufferStatus(GL_FRAMEBUFFER)`. It does not bind a framebuffer or clear any driver error.

**Parameters:**  
`session`: Initialized storage; call on the original rendering thread with that context current while the session is active.

**Returns:** The raw native status; use `LUMGLLIB_FRAMEBUFFER_COMPLETE` for completeness. Zero means the query is unavailable or returned no valid status. An incomplete framebuffer status is not remapped to a Catalyst Result.

**C++:** `gl_diagnostics_get_framebuffer_status`.

### lumgl_diagnostics_stop

```c
void lumgl_diagnostics_stop(LUMGLLIB_DIAGNOSTICS* session);
```

Unregisters the driver callback, restores only the switches Lumen enabled, and clears the session. If no callback was installed, none is changed. Calling again on stopped storage has no effect.

**Parameters:**  
`session`: Initialized storage; for an active session, keep its original context current on the associated render thread until stop returns. Do not call from inside a diagnostic callback.

**C++:** `gl_diagnostics_stop`.

### lumgl_renderer_init

```c
void lumgl_renderer_init(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface, const LUMGLLIB_CALLBACKS* callbacks);
```

Copy the optional surface and hook tables, making the renderer uncapped and initially leaving the swap interval unspecified and resetting viewport, first-frame, and timing state. The initialization makes no native calls and can replace a previous binding whose callbacks have finished. Lumen owns no resources requiring destruction.

**Parameters:**\
`renderer`: Writable object separate from the input tables.\
`surface`: Readable table with all required callbacks initialized, or null to begin detached.\
`callbacks`: Readable table with absent hooks set to null.

**C++:** `gl_renderer_init`.

### lumgl_renderer_set_surface

```c
CATALYST_RESULT lumgl_renderer_set_surface(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface);
```

Copy a replacement surface, or detach when `surface` is null. Call on the render thread, outside frame and layer callbacks. A successful change resets viewport, the first-presentation hook, and timing history without discarding registered layers or the requested frame cap or swap interval. Explicit detach does not invoke surface callbacks. Lumen does not release the old surface or acquire a native loan for the new one; the caller is responsible for their native lifetimes and must permit the replacement's synchronous `make_current` callback to bind on this thread. Reusing a layer requires the layer's resources to be valid in the replacement context. Tables with identical callbacks and context are a no-op; detach explicitly before reattaching the same table as a new logical target.

Failure leaves the prior renderer binding and state unchanged; the replacement's callback may already have changed the thread's current native context. Subsequent operations call the active surface's `make_current` before GL work. Surface implementations which rely on an external native binding must restore it before resuming the old target.

**Parameters:**\
`renderer`: Initialized renderer.\
`surface`: Readable replacement dispatch table with all required callbacks, or null to detach.

**Context:** `0x06`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| Already detached | `SUCCESS_NOOP` | `0x01` | 0 |
| Detached | `SUCCESS` | `0x02` | 0 |
| Same surface | `SUCCESS_NOOP` | `0x03` | 0 |
| Nonzero frame cap with no replacement clock | `ERROR_SYSTEM_NOT_SUPPORTED` | `0x04` | 0 |
| Replacement bind failed | Callback status | `0x05` | Callback detail |
| Replacement swap interval failed | Callback status | `0x06` | Callback detail |
| Replacement active | `SUCCESS` | `0x07` | 0 |

**C++:** `gl_renderer_set_surface`.

### lumgl_renderer_reserve_layers

```c
void lumgl_renderer_reserve_layers(LUMGLLIB_RENDERER* renderer, LUMGLLIB_LAYER* storage, CATALYST_NUINT capacity, LUMGLLIB_LAYER_ERROR on_error, void* error_context);
```

Bind a fresh empty registry without allocating. The caller may reclaim previously borrowed storage and contexts once this call replaces the old binding. Call on the owning render thread outside any renderer callbacks or frame step. The caller holds the storage and each registered context alive until removed or the registry is replaced, and does not directly modify live entries.

**Parameters:**\
`renderer`: Writable initialized renderer.\
`storage`: Caller-owned array of the actual C ABI layer type, writable for at least `capacity` elements; may be null if capacity is zero.\
`capacity`: Number of writable layer slots.\
`on_error`: Optional diagnostic observer.\
`error_context`: Borrowed value to pass to the observer.

**C++:** `gl_renderer_reserve_layers`.

### lumgl_renderer_register_layer

```c
CATALYST_RESULT lumgl_renderer_register_layer(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_LAYER* layer);
```

Copy the layer behind all previously registered layers. An identical draw and context pair is a successful no-op, even if full. A new layer does not replace an existing registration. Call on the owning render thread outside any renderer callbacks or frame step.

**Parameters:**\
`renderer`: Writable initialized renderer.\
`layer`: Readable layer with a non-null draw operation; the operation and context remain borrowed.

**Context:** `0x04`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01040100` | `SUCCESS_NOOP` | Check for an existing matching layer | — |
| `0x90040200` | `ERROR_BUFFER_OVERFLOW` | Append to a full registry | — |
| `0x00040300` | `SUCCESS` | Register layer | — |

**C++:** `gl_renderer_register_layer`.

### lumgl_renderer_unregister_layer

```c
CATALYST_BOOL lumgl_renderer_unregister_layer(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_LAYER* layer);
```

Remove the matching draw and context pair. Remaining layers retain their registration order; the removed layer's context may be reclaimed. Call on the owning render thread outside any renderer callbacks or frame step.

**Parameters:**\
`renderer`: Writable initialized renderer.\
`layer`: Readable layer to match.

**Returns:** Catalyst true if a matching layer was removed, otherwise Catalyst false.

**C++:** `gl_renderer_unregister_layer`.

### lumgl_layer_draw_clear_color

```c
CATALYST_RESULT lumgl_layer_draw_clear_color(void* context, CATALYST_UINT width, CATALYST_UINT height);
```

Replace the current framebuffer's visible color using the pixel supplied as context. The existing current context, viewport, write masks, and clear coverage must remain appropriate for the requested draw.

**Parameters:**\
`context`: Borrowed pointer to a readable `LUMRDLIB_PIXEL`.\
`width`: Framebuffer width in pixels.\
`height`: Framebuffer height in pixels.

**Context:** `0x05`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01050100` | `SUCCESS_NOOP` | Skip an empty framebuffer | — |
| `0x800502DD` | `ERROR` | Clear the color buffer | OpenGL error identifier |
| `0x00050300` | `SUCCESS` | Clear completed | — |
| `0xC0050404` | `FATAL` | Detect OpenGL out-of-memory while clearing | OpenGL out-of-memory |
| `0xC0050406` | `FATAL` | Detect a lost context while clearing | OpenGL context lost |

**C++:** `gl_layer_draw_clear_color`.

### lumgl_renderer_set_vsync

A successful request is retained when replacing the surface. When detached, it is recorded without any native call (`SUCCESS`, context `0x01`, operation `0x03`).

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

A positive cap can be set while detached; a replacement surface must supply a clock while this cap is set.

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

### lumgl_renderer_set_average_timing

<span data-heading-badge="CATALYST_SUPPORTS_DOUBLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_DOUBLE to be 1"></span>

```c
void lumgl_renderer_set_average_timing(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled);
```

Enable or disable average interval timing on the owning render thread. Disabled at initialization. A change resets the average; setting the same value preserves it. It does not change the frame cap or the rolling FPS measurement. No extra clock reads are made.

**Parameters:**\
`renderer`: Initialized renderer on its owning render thread.\
`enabled`: `CATALYST_TRUE` to measure average intervals; `CATALYST_FALSE` to stop and clear the average.

**See Also:** [`lumgl_renderer_get_average_timing`](#lumgl_renderer_get_average_timing).

### lumgl_renderer_get_average_timing

<span data-heading-badge="CATALYST_SUPPORTS_DOUBLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_DOUBLE to be 1"></span>

```c
void lumgl_renderer_get_average_timing(const LUMGLLIB_RENDERER* renderer, CATALYST_DOUBLE* average_ticks, CATALYST_ULONG* frequency);
```

Write both outputs. A timed frame becomes eligible only after an exact successful presentation, and its timestamp is the frame start. The second timed presentation sets the first interval. Later intervals contribute 10% to the prior average, retaining 90% of it; a zero average instead takes the new interval directly. Timing starts fresh after replacing or detaching the surface, or after the next successful presentation with a changed frequency or a backward tick. Skipped frames and failed presentations are not samples. Idle time between presentations is included.

**Parameters:**\
`renderer`: Initialized renderer on its owning render thread.\
`average_ticks`: Non-null output for the interval, in clock ticks, or zero when unavailable.\
`frequency`: Non-null output for clock ticks per second; zero when disabled or before a usable interval, including on a surface with no clock. When positive, divide the interval by this frequency for seconds.

**See Also:** [`lumgl_renderer_set_average_timing`](#lumgl_renderer_set_average_timing), [`lumgl_renderer_get_measured_fps`](#lumgl_renderer_get_measured_fps).

### lumgl_renderer_step

While detached, returns `SUCCESS_NOOP` (operation `0x16`) without calling a surface or a hook.

```c
CATALYST_RESULT lumgl_renderer_step(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color);
```

Sample time if available. Return without binding or drawing when the software cap says the next frame is not due. If due, query drawable size; if either dimension is zero, return without binding or drawing. Bind the context, apply a changed viewport, call `frame_start`, clear the color buffer, call `draw_layers`, draw registered layers in order, and present. An ordinary registered-layer warning or error does not stop later registered layers. The observer receives diagnostics and the frame reports a partial warning after successful presentation and post-presentation hooks; a fatal layer result, OpenGL out-of-memory, or a lost context aborts the frame. Recoverable native GL flags are drained before drawing the next layer. The standalone `draw_layers` hook keeps its original abort-on-error behavior. On exact successful presentation, record timing, mark the first frame once, and run the applicable post-presentation hooks. Lumen does not process native events, wait, retry, or attempt to roll back pixels or presentation on failure. Unless recovered by layer isolation, a warning or failure interrupts the remaining steps. The caller may read `wait_ticks` and `tick_frequency` to schedule the next step.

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
| `0x00031100` | `SUCCESS` | Frame presented without layer diagnostics and applicable hooks completed | — |
| `0xSS0312DD` | Draw operation's fatal status | Stop after a fatal registered-layer result | Callback detail |
| `0x800313DD` | `ERROR` | Deliver a registered layer's native GL diagnostic to the observer | OpenGL error identifier |
| `0xC0031404` | `FATAL` | Stop after detecting OpenGL out-of-memory | OpenGL out-of-memory |
| `0xC0031406` | `FATAL` | Stop after detecting a lost GL context | OpenGL context lost |
| `0x41031500` | `WARNING_PARTIAL` | Present despite recovered registered-layer issues | — |

**C++:** `gl_renderer_step`.

### lumgl_renderer_render

```c
CATALYST_RESULT lumgl_renderer_render(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color);
```

Explicitly render and present a frame using the same stage order, drawing, diagnostics, and timing history as [`lumgl_renderer_step`](#lumgl_renderer_step), but do not wait for the current software cap. This does not change the requested cap. Use the same renderer and color preconditions. A detached or zero-area target is a successful no-op, and an unsuccessful presentation is not recorded.

**Context:** `0x07`. Operation and detail meanings are the same as for [`lumgl_renderer_step`](#lumgl_renderer_step), except paced operation `0x03` is not reached.

**C++:** `gl_renderer_render`.

### lumgl_renderer_clear

```c
CATALYST_RESULT lumgl_renderer_clear(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color, CATALYST_BOOL depth);
```

Explicitly clear and present one frame without the software cap, the aggregate draw callback, or registered layers. This calls the same frame-start, first-presentation, and frame-end hooks as a successful normal frame. Color is always cleared. When `depth` is true, clear the depth buffer to the current GL clear value; the caller must supply a suitable depth attachment and preserve the write mask. Call on the owning render thread with an initialized renderer. Detached and zero-area targets are successful no-ops.

**Context:** `0x08`. Reachable operation and detail meanings are the same as for [`lumgl_renderer_step`](#lumgl_renderer_step).

**C++:** `gl_renderer_clear`.
