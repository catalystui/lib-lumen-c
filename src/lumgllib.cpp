#include "lumgllib.internal.hpp"

using namespace catalyst;

/* OpenGL uses the platform C ABI on the supported Linux x64 and Darwin arm64 targets. */
extern "C" {
    typedef void LUMGL_GL_GET_INTEGER(UINT name, INT* value);
    typedef void LUMGL_GL_CAPABILITY(UINT name);
    typedef UINT LUMGL_GL_CHECK_FRAMEBUFFER(UINT target);
    typedef void LUMGL_GL_MESSAGE(UINT source, UINT type, UINT id, UINT severity, INT length, const char* message, const void* user);
    typedef void LUMGL_GL_INSTALL_CALLBACK(LUMGL_GL_MESSAGE* callback, const void* user);
}

enum {
    GL_DIAGNOSTIC_FRAMEBUFFER = 0x8D40,
    GL_DIAGNOSTIC_OUTPUT = 0x92E0,
    GL_DIAGNOSTIC_SYNCHRONOUS = 0x8242
};

extern "C" {
static void diagnostic_message(UINT source, UINT type, UINT id, UINT severity, INT length, const char* message, const void* user) {
    const OPENGL_DIAGNOSTICS* session = (const OPENGL_DIAGNOSTICS*) user;
    if (length < 0 || (length != 0 && message == 0)) return;
    const NUINT size = (NUINT) length;
    if ((ULONG) size != (ULONG) length) return;
    session->sink(session->sink_context, source, type, id, severity, (const BYTE*) message, size);
}
}

static BOOL diagnostic_extension(const OPENGL_DIAGNOSTIC_PROVIDER* provider, BYTE extension) {
    return provider->has_extension != 0 && provider->has_extension(provider->context, extension) ? TRUE : FALSE;
}

static BOOL diagnostic_version(const OPENGL_DIAGNOSTIC_PROVIDER* provider, UINT major, UINT minor) {
    return provider->major_version > major || (provider->major_version == major && provider->minor_version >= minor) ? TRUE : FALSE;
}

CATALYST_BOOL lumgl_diagnostics_start(LUMGLLIB_DIAGNOSTICS* session, const LUMGLLIB_DIAGNOSTIC_PROVIDER* provider, LUMGLLIB_DIAGNOSTIC_SINK sink, void* sink_context) {
    const OPENGL_DIAGNOSTICS empty = OPENGL_DIAGNOSTICS();
    *session = empty;
    if (diagnostic_version(provider, 3, 0) || diagnostic_extension(provider, LUMGLLIB_DIAGNOSTIC_EXTENSION_ARB_FRAMEBUFFER_OBJECT)) {
        session->framebuffer_proc = provider->get_proc(provider->context, LUMGLLIB_DIAGNOSTIC_PROC_CHECK_FRAMEBUFFER_STATUS);
    }
    if (sink == 0) return FALSE;

    OPENGL_DIAGNOSTIC_PROC callback = 0;
    const BOOL core = diagnostic_version(provider, 4, 3) || diagnostic_extension(provider, LUMGLLIB_DIAGNOSTIC_EXTENSION_KHR_DEBUG) ? TRUE : FALSE;
    if (core) callback = provider->get_proc(provider->context, LUMGLLIB_DIAGNOSTIC_PROC_DEBUG_MESSAGE_CALLBACK);
    if (callback == 0 && diagnostic_extension(provider, LUMGLLIB_DIAGNOSTIC_EXTENSION_ARB_DEBUG_OUTPUT)) {
        callback = provider->get_proc(provider->context, LUMGLLIB_DIAGNOSTIC_PROC_DEBUG_MESSAGE_CALLBACK_ARB);
    }
    if (callback == 0) return FALSE;

    LUMGL_GL_GET_INTEGER* get = (LUMGL_GL_GET_INTEGER*) provider->get_proc(provider->context, LUMGLLIB_DIAGNOSTIC_PROC_GET_INTEGER);
    if (get == 0) return FALSE;
    INT synchronous = 0;
    get(GL_DIAGNOSTIC_SYNCHRONOUS, &synchronous);
    INT output = 1;
    if (core) get(GL_DIAGNOSTIC_OUTPUT, &output);

    if (output == 0 || synchronous == 0) {
        LUMGL_GL_CAPABILITY* enable = (LUMGL_GL_CAPABILITY*) provider->get_proc(provider->context, LUMGLLIB_DIAGNOSTIC_PROC_ENABLE);
        OPENGL_DIAGNOSTIC_PROC disable_proc = provider->get_proc(provider->context, LUMGLLIB_DIAGNOSTIC_PROC_DISABLE);
        if (enable == 0 || disable_proc == 0) return FALSE;

        const BOOL enable_output = output == 0 ? TRUE : FALSE;
        const BOOL enable_synchronous = synchronous == 0 ? TRUE : FALSE;
        if (enable_synchronous) {
            enable(GL_DIAGNOSTIC_SYNCHRONOUS);
            get(GL_DIAGNOSTIC_SYNCHRONOUS, &synchronous);
        }
        if (synchronous != 0 && enable_output) {
            enable(GL_DIAGNOSTIC_OUTPUT);
            get(GL_DIAGNOSTIC_OUTPUT, &output);
        }
        if (output == 0 || synchronous == 0) {
            if (enable_synchronous && synchronous != 0) ((LUMGL_GL_CAPABILITY*) disable_proc)(GL_DIAGNOSTIC_SYNCHRONOUS);
            return FALSE;
        }
        session->disable_proc = disable_proc;
        session->restore_output = enable_output;
        session->restore_synchronous = enable_synchronous;
    }

    session->sink = sink;
    session->sink_context = sink_context;
    session->callback_proc = callback;
    ((LUMGL_GL_INSTALL_CALLBACK*) callback)(diagnostic_message, session);
    return TRUE;
}

CATALYST_UINT lumgl_diagnostics_get_framebuffer_status(const LUMGLLIB_DIAGNOSTICS* session) {
    if (session->framebuffer_proc == 0) return 0;
    return ((LUMGL_GL_CHECK_FRAMEBUFFER*) session->framebuffer_proc)(GL_DIAGNOSTIC_FRAMEBUFFER);
}

void lumgl_diagnostics_stop(LUMGLLIB_DIAGNOSTICS* session) {
    if (session->callback_proc != 0) {
        ((LUMGL_GL_INSTALL_CALLBACK*) session->callback_proc)(0, 0);
        LUMGL_GL_CAPABILITY* disable = (LUMGL_GL_CAPABILITY*) session->disable_proc;
        if (session->restore_output) disable(GL_DIAGNOSTIC_OUTPUT);
        if (session->restore_synchronous) disable(GL_DIAGNOSTIC_SYNCHRONOUS);
    }
    const OPENGL_DIAGNOSTICS empty = OPENGL_DIAGNOSTICS();
    *session = empty;
}

/* Vendor errors do not fit in a Result byte; use stable small identifiers. */
static DETAIL_CODE gl_error_detail(UINT error) {
    switch (error) {
        case OPENGL_ERROR_INVALID_ENUM: return 1;
        case OPENGL_ERROR_INVALID_VALUE: return 2;
        case OPENGL_ERROR_INVALID_OPERATION: return 3;
        case OPENGL_ERROR_OUT_OF_MEMORY: return 4;
        case OPENGL_ERROR_INVALID_FRAMEBUFFER_OPERATION: return 5;
        case OPENGL_ERROR_CONTEXT_LOST: return 6;
        default: return 0;
    }
}

static BOOL gl_error_is_fatal(UINT error) {
    if (error == OPENGL_ERROR_OUT_OF_MEMORY) return TRUE;
    if (error == OPENGL_ERROR_CONTEXT_LOST) return TRUE;
    return FALSE;
}

static RESULT callback_result(CATALYST_RESULT value, CONTEXT_CODE context, OPERATION_CODE operation) {
    if (value.status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, context, operation, value.status);
    return RESULT(value.status, context, operation, value.detail);
}

static NUINT find_layer(const OPENGL_RENDERER* renderer, const OPENGL_LAYER* layer) {
    for (NUINT index = 0; index < renderer->layer_count; ++index) {
        const OPENGL_LAYER* current = renderer->layers + index;
        if (current->draw == layer->draw && current->context == layer->context) return index;
    }
    return renderer->layer_count;
}

static ULONG tick_interval(ULONG frequency, UINT fps) {
    const ULONG rate = (ULONG) fps;
    const ULONG ticks = frequency / rate;
    if (frequency % rate != 0) return ticks + (ULONG) 1;
    return ticks;
}

#if CATALYST_SUPPORTS_DOUBLE
static void reset_average_timing(OPENGL_RENDERER* renderer) {
    renderer->average_frame_count = 0;
    renderer->average_ticks = (DOUBLE) 0;
}
#endif

static void record_frame(OPENGL_RENDERER* renderer, ULONG tick, ULONG frequency) {
    if (renderer->tick_frequency != frequency || tick < renderer->last_tick) {
        renderer->sample_count = 0;
        renderer->next_sample = 0;
        renderer->elapsed_ticks = 0;
#if CATALYST_SUPPORTS_DOUBLE
        reset_average_timing(renderer);
#endif
    } else {
        renderer->elapsed_ticks = tick - renderer->last_tick;
        renderer->samples[renderer->next_sample] = renderer->elapsed_ticks;
        ++renderer->next_sample;
        if (renderer->next_sample == LUMGLLIB_SAMPLE_COUNT) renderer->next_sample = 0;
        if (renderer->sample_count < LUMGLLIB_SAMPLE_COUNT) ++renderer->sample_count;
    }
#if CATALYST_SUPPORTS_DOUBLE
    if (renderer->average_timing_enabled) {
        if (renderer->average_frame_count == 0) {
            renderer->average_frame_count = 1;
        } else {
            const DOUBLE interval = (DOUBLE) renderer->elapsed_ticks;
            if (renderer->average_ticks <= (DOUBLE) 0) {
                renderer->average_ticks = interval;
            } else {
                renderer->average_ticks = (DOUBLE) 0.9 * renderer->average_ticks + (DOUBLE) 0.1 * interval;
            }
            renderer->average_frame_count = 2;
        }
    }
#endif
    renderer->last_tick = tick;
    renderer->tick_frequency = frequency;
}

static void reset_surface_state(OPENGL_RENDERER* renderer) {
    renderer->width = 0;
    renderer->height = 0;
    renderer->viewport_set = FALSE;
    renderer->presented = FALSE;
    renderer->last_tick = 0;
    renderer->tick_frequency = 0;
    renderer->elapsed_ticks = 0;
    renderer->wait_ticks = 0;
    renderer->sample_count = 0;
    renderer->next_sample = 0;
#if CATALYST_SUPPORTS_DOUBLE
    reset_average_timing(renderer);
#endif
}

void lumgl_renderer_init(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface, const LUMGLLIB_CALLBACKS* callbacks) {
    const OPENGL_SURFACE detached = OPENGL_SURFACE();
    renderer->surface = surface != 0 ? *surface : detached;
    renderer->callbacks = *callbacks;
    lumgl_renderer_reserve_layers(renderer, 0, 0, 0, 0);
    renderer->target_fps = 0;
    renderer->vsync_requested = FALSE;
    renderer->vsync_enabled = FALSE;
#if CATALYST_SUPPORTS_DOUBLE
    renderer->average_timing_enabled = FALSE;
#endif
    reset_surface_state(renderer);
}

static BOOL is_same_surface(const OPENGL_SURFACE* left, const OPENGL_SURFACE* right) {
    return left->context == right->context &&
           left->make_current == right->make_current &&
           left->get_framebuffer_size == right->get_framebuffer_size &&
           left->present == right->present &&
           left->set_vsync == right->set_vsync &&
           left->get_time == right->get_time ? TRUE : FALSE;
}

CATALYST_RESULT lumgl_renderer_set_surface(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface) {
    if (surface == 0) {
        if (renderer->surface.make_current == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x06, 0x01, 0);
        const OPENGL_SURFACE detached = OPENGL_SURFACE();
        renderer->surface = detached;
        reset_surface_state(renderer);
        return RESULT(STATUS_CODE_SUCCESS, 0x06, 0x02, 0);
    }

    if (is_same_surface(&renderer->surface, surface)) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x06, 0x03, 0);
    if (renderer->target_fps != 0 && surface->get_time == 0) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x06, 0x04, 0);
    const CATALYST_RESULT bind = surface->make_current(surface->context);
    if (!status_code_is_success(bind.status)) return callback_result(bind, 0x06, 0x05);
    if (renderer->vsync_requested) {
        const CATALYST_RESULT vsync = surface->set_vsync(surface->context, renderer->vsync_enabled);
        if (!status_code_is_success(vsync.status)) return callback_result(vsync, 0x06, 0x06);
    }

    renderer->surface = *surface;
    reset_surface_state(renderer);
    return RESULT(STATUS_CODE_SUCCESS, 0x06, 0x07, 0);
}

void lumgl_renderer_reserve_layers(LUMGLLIB_RENDERER* renderer, LUMGLLIB_LAYER* storage, CATALYST_NUINT capacity, LUMGLLIB_LAYER_ERROR on_error, void* error_context) {
    renderer->layers = storage;
    renderer->layer_capacity = capacity;
    renderer->layer_count = 0;
    renderer->layer_error = on_error;
    renderer->layer_error_context = error_context;
}

CATALYST_RESULT lumgl_renderer_register_layer(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_LAYER* layer) {
    if (find_layer(renderer, layer) != renderer->layer_count) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x04, 0x01, 0);
    if (renderer->layer_count == renderer->layer_capacity) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x04, 0x02, 0);
    renderer->layers[renderer->layer_count] = *layer;
    ++renderer->layer_count;
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x03, 0);
}

CATALYST_BOOL lumgl_renderer_unregister_layer(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_LAYER* layer) {
    NUINT index = find_layer(renderer, layer);
    if (index == renderer->layer_count) return FALSE;
    --renderer->layer_count;
    while (index < renderer->layer_count) {
        renderer->layers[index] = renderer->layers[(NUINT) (index + (NUINT) 1)];
        ++index;
    }
    return TRUE;
}

CATALYST_RESULT lumgl_layer_draw_clear_color(void* context, CATALYST_UINT width, CATALYST_UINT height) {
    if (width == 0 || height == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x05, 0x01, 0);
    lumgl_native_clear(*(const RENDER_PIXEL*) context, FALSE);
    const UINT error = lumgl_native_get_error();
    if (gl_error_is_fatal(error)) return RESULT(STATUS_CODE_FATAL, 0x05, 0x04, gl_error_detail(error));
    if (error != OPENGL_ERROR_NONE) return RESULT(STATUS_CODE_ERROR, 0x05, 0x02, gl_error_detail(error));
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x03, 0);
}

CATALYST_RESULT lumgl_renderer_set_vsync(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled) {
    if (renderer->surface.make_current == 0) {
        renderer->vsync_requested = TRUE;
        renderer->vsync_enabled = enabled;
        return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x03, 0);
    }
    const CATALYST_RESULT bind = renderer->surface.make_current(renderer->surface.context);
    if (!status_code_is_success(bind.status)) return callback_result(bind, 0x01, 0x01);
    const CATALYST_RESULT value = renderer->surface.set_vsync(renderer->surface.context, enabled);
    if (status_code_is_success(value.status)) {
        renderer->vsync_requested = TRUE;
        renderer->vsync_enabled = enabled;
    }
    return callback_result(value, 0x01, 0x02);
}

CATALYST_RESULT lumgl_renderer_set_target_fps(LUMGLLIB_RENDERER* renderer, CATALYST_UINT frames_per_second) {
    if (frames_per_second != 0 && renderer->surface.make_current != 0 && renderer->surface.get_time == 0) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x02, 0x01, 0);
    if (renderer->target_fps == frames_per_second) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x02, 0x02, 0);
    renderer->target_fps = frames_per_second;
    renderer->wait_ticks = 0;
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x03, 0);
}

CATALYST_UINT lumgl_renderer_get_measured_fps(const LUMGLLIB_RENDERER* renderer) {
    const ULONG count = (ULONG) renderer->sample_count;
    if (count == 0) return 0;
    /* Accumulate the mean without overflowing a full-width timer counter. */
    ULONG quotient = 0;
    ULONG remainder = 0;
    for (NUINT index = 0; index < renderer->sample_count; ++index) {
        quotient += renderer->samples[index] / count;
        remainder += renderer->samples[index] % count;
    }
    const ULONG average = quotient + remainder / count;
    if (average == 0) return 0;
    const ULONG fps = renderer->tick_frequency / average;
    return fps <= (ULONG) CATALYST_UINT_MAX ? (UINT) fps : CATALYST_UINT_MAX;
}

#if CATALYST_SUPPORTS_DOUBLE
void lumgl_renderer_set_average_timing(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled) {
    if (renderer->average_timing_enabled == enabled) return;
    renderer->average_timing_enabled = enabled;
    reset_average_timing(renderer);
}

void lumgl_renderer_get_average_timing(const LUMGLLIB_RENDERER* renderer, CATALYST_DOUBLE* average_ticks, CATALYST_ULONG* frequency) {
    if (renderer->average_frame_count == 2) {
        *average_ticks = renderer->average_ticks;
        *frequency = renderer->tick_frequency;
    } else {
        *average_ticks = (DOUBLE) 0;
        *frequency = 0;
    }
}
#endif

static RESULT frame(OPENGL_RENDERER* renderer, RENDER_PIXEL color, BOOL paced, BOOL draw_layers, BOOL depth, CONTEXT_CODE context) {
    renderer->wait_ticks = 0;
    if (renderer->surface.make_current == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x16, 0);
    ULONG tick = 0;
    ULONG frequency = 0;
    if (renderer->surface.get_time != 0) {
        const CATALYST_RESULT clock = renderer->surface.get_time(renderer->surface.context, &tick, &frequency);
        if (clock.status != STATUS_CODE_SUCCESS) return callback_result(clock, context, 0x01);
        if (frequency == 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, context, 0x02, 0);
        if (paced && renderer->target_fps != 0 && frequency == renderer->tick_frequency && tick >= renderer->last_tick) {
            const ULONG interval = tick_interval(frequency, renderer->target_fps);
            const ULONG elapsed = tick - renderer->last_tick;
            if (elapsed < interval) {
                renderer->wait_ticks = interval - elapsed;
                return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x03, 0);
            }
        }
    }
    UINT width = 0;
    UINT height = 0;
    const CATALYST_RESULT size = renderer->surface.get_framebuffer_size(renderer->surface.context, &width, &height);
    if (size.status != STATUS_CODE_SUCCESS) return callback_result(size, context, 0x04);
    if (width == 0 || height == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x05, 0);
    if (width > (UINT) CATALYST_INT_MAX || height > (UINT) CATALYST_INT_MAX) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x06, 0);

    const CATALYST_RESULT bind = renderer->surface.make_current(renderer->surface.context);
    if (!status_code_is_success(bind.status)) return callback_result(bind, context, 0x07);
    UINT error = lumgl_native_get_error();
    if (error != OPENGL_ERROR_NONE) return RESULT(STATUS_CODE_ERROR, context, 0x08, gl_error_detail(error));
    if (!renderer->viewport_set || renderer->width != width || renderer->height != height) {
        lumgl_native_set_viewport(width, height);
        error = lumgl_native_get_error();
        if (error != OPENGL_ERROR_NONE) return RESULT(STATUS_CODE_ERROR, context, 0x09, gl_error_detail(error));
        renderer->width = width;
        renderer->height = height;
        renderer->viewport_set = TRUE;
    }
    if (renderer->callbacks.frame_start != 0) {
        const CATALYST_RESULT start = renderer->callbacks.frame_start(renderer->callbacks.context, width, height);
        if (!status_code_is_success(start.status)) return callback_result(start, context, 0x0A);
    }

    lumgl_native_clear(color, depth);
    error = lumgl_native_get_error();
    if (error != OPENGL_ERROR_NONE) return RESULT(STATUS_CODE_ERROR, context, 0x0B, gl_error_detail(error));
    if (draw_layers && renderer->callbacks.draw_layers != 0) {
        const CATALYST_RESULT draw = renderer->callbacks.draw_layers(renderer->callbacks.context, width, height);
        if (!status_code_is_success(draw.status)) return callback_result(draw, context, 0x0C);
        error = lumgl_native_get_error();
        if (error != OPENGL_ERROR_NONE) return RESULT(STATUS_CODE_ERROR, context, 0x0D, gl_error_detail(error));
    }

    BOOL layerFailed = FALSE;
    for (NUINT index = 0; draw_layers && index < renderer->layer_count; ++index) {
        const OPENGL_LAYER* layer = renderer->layers + index;
        const CATALYST_RESULT draw = layer->draw(layer->context, width, height);
        if (!status_code_is_success(draw.status)) {
            if (renderer->layer_error != 0) renderer->layer_error(renderer->layer_error_context, layer, draw);
            if (status_code_is_fatal(draw.status)) return callback_result(draw, context, 0x12);
            layerFailed = TRUE;
        }
        error = lumgl_native_get_error();
        while (error != OPENGL_ERROR_NONE) {
            if (gl_error_is_fatal(error)) {
                const RESULT fatal(STATUS_CODE_FATAL, context, 0x14, gl_error_detail(error));
                if (renderer->layer_error != 0) renderer->layer_error(renderer->layer_error_context, layer, fatal);
                return fatal;
            }
            layerFailed = TRUE;
            if (renderer->layer_error != 0) renderer->layer_error(renderer->layer_error_context, layer, RESULT(STATUS_CODE_ERROR, context, 0x13, gl_error_detail(error)));
            error = lumgl_native_get_error();
        }
    }

    const CATALYST_RESULT present = renderer->surface.present(renderer->surface.context);
    if (present.status != STATUS_CODE_SUCCESS) return callback_result(present, context, 0x0E);
    if (frequency != 0) record_frame(renderer, tick, frequency);

    if (!renderer->presented) {
        renderer->presented = TRUE;
        if (renderer->callbacks.first_present != 0) {
            const CATALYST_RESULT first = renderer->callbacks.first_present(renderer->callbacks.context, width, height);
            if (!status_code_is_success(first.status)) return callback_result(first, context, 0x0F);
        }
    }
    if (renderer->callbacks.frame_end != 0) {
        const CATALYST_RESULT end = renderer->callbacks.frame_end(renderer->callbacks.context, width, height);
        if (!status_code_is_success(end.status)) return callback_result(end, context, 0x10);
    }
    if (layerFailed) return RESULT(STATUS_CODE_WARNING_PARTIAL, context, 0x15, 0);
    return RESULT(STATUS_CODE_SUCCESS, context, 0x11, 0);
}

CATALYST_RESULT lumgl_renderer_step(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color) {
    return frame(renderer, color, TRUE, TRUE, FALSE, 0x03);
}

CATALYST_RESULT lumgl_renderer_render(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color) {
    return frame(renderer, color, FALSE, TRUE, FALSE, 0x07);
}

CATALYST_RESULT lumgl_renderer_clear(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color, CATALYST_BOOL depth) {
    return frame(renderer, color, FALSE, FALSE, depth, 0x08);
}
