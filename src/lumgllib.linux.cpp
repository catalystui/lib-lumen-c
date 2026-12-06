#include "lumgllib.hpp"
#include <GL/gl.h>

using namespace catalyst;

/* Vendor errors do not fit in a Result byte; use stable small identifiers. */
static DETAIL_CODE gl_error_detail(GLenum error) {
    switch (error) {
        case GL_INVALID_ENUM: return 1;
        case GL_INVALID_VALUE: return 2;
        case GL_INVALID_OPERATION: return 3;
        case GL_OUT_OF_MEMORY: return 4;
        case GL_INVALID_FRAMEBUFFER_OPERATION: return 5;
        #if defined(GL_CONTEXT_LOST)
            case GL_CONTEXT_LOST: return 6;
        #endif
        default: return 0;
    }
}

static BOOL gl_error_is_fatal(GLenum error) {
    if (error == GL_OUT_OF_MEMORY) return TRUE;
    #if defined(GL_CONTEXT_LOST)
        if (error == GL_CONTEXT_LOST) return TRUE;
    #endif
    return FALSE;
}

static RESULT callback_result(CATALYST_RESULT value, CONTEXT_CODE context, OPERATION_CODE operation) {
    if (value.status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, context, operation, value.status);
    return RESULT(value.status, context, operation, value.detail);
}

static void clear_color(RENDER_PIXEL color) {
    const GLfloat scale = 255.0f;
    glClearColor((GLfloat) color.red / scale, (GLfloat) color.green / scale, (GLfloat) color.blue / scale, (GLfloat) color.alpha / scale);
    glClear(GL_COLOR_BUFFER_BIT);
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

static void record_frame(OPENGL_RENDERER* renderer, ULONG tick, ULONG frequency) {
    if (renderer->tick_frequency != frequency || tick < renderer->last_tick) {
        renderer->sample_count = 0;
        renderer->next_sample = 0;
        renderer->elapsed_ticks = 0;
    } else {
        renderer->elapsed_ticks = tick - renderer->last_tick;
        renderer->samples[renderer->next_sample] = renderer->elapsed_ticks;
        ++renderer->next_sample;
        if (renderer->next_sample == LUMGLLIB_SAMPLE_COUNT) renderer->next_sample = 0;
        if (renderer->sample_count < LUMGLLIB_SAMPLE_COUNT) ++renderer->sample_count;
    }
    renderer->last_tick = tick;
    renderer->tick_frequency = frequency;
}

void lumgl_renderer_init(LUMGLLIB_RENDERER* renderer, const LUMGLLIB_SURFACE* surface, const LUMGLLIB_CALLBACKS* callbacks) {
    renderer->surface = *surface;
    renderer->callbacks = *callbacks;
    lumgl_renderer_reserve_layers(renderer, 0, 0, 0, 0);
    renderer->width = 0;
    renderer->height = 0;
    renderer->target_fps = 0;
    renderer->viewport_set = FALSE;
    renderer->presented = FALSE;
    renderer->last_tick = 0;
    renderer->tick_frequency = 0;
    renderer->elapsed_ticks = 0;
    renderer->wait_ticks = 0;
    renderer->sample_count = 0;
    renderer->next_sample = 0;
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
    clear_color(*(const RENDER_PIXEL*) context);
    const GLenum error = glGetError();
    if (gl_error_is_fatal(error)) return RESULT(STATUS_CODE_FATAL, 0x05, 0x04, gl_error_detail(error));
    if (error != GL_NO_ERROR) return RESULT(STATUS_CODE_ERROR, 0x05, 0x02, gl_error_detail(error));
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x03, 0);
}

CATALYST_RESULT lumgl_renderer_set_vsync(LUMGLLIB_RENDERER* renderer, CATALYST_BOOL enabled) {
    const CATALYST_RESULT bind = renderer->surface.make_current(renderer->surface.context);
    if (!status_code_is_success(bind.status)) return callback_result(bind, 0x01, 0x01);
    const CATALYST_RESULT value = renderer->surface.set_vsync(renderer->surface.context, enabled);
    return callback_result(value, 0x01, 0x02);
}

CATALYST_RESULT lumgl_renderer_set_target_fps(LUMGLLIB_RENDERER* renderer, CATALYST_UINT frames_per_second) {
    if (frames_per_second != 0 && renderer->surface.get_time == 0) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x02, 0x01, 0);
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

CATALYST_RESULT lumgl_renderer_step(LUMGLLIB_RENDERER* renderer, LUMRDLIB_PIXEL color) {
    renderer->wait_ticks = 0;
    ULONG tick = 0;
    ULONG frequency = 0;
    if (renderer->surface.get_time != 0) {
        const CATALYST_RESULT clock = renderer->surface.get_time(renderer->surface.context, &tick, &frequency);
        if (clock.status != STATUS_CODE_SUCCESS) return callback_result(clock, 0x03, 0x01);
        if (frequency == 0) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x03, 0x02, 0);
        if (renderer->target_fps != 0 && frequency == renderer->tick_frequency && tick >= renderer->last_tick) {
            const ULONG interval = tick_interval(frequency, renderer->target_fps);
            const ULONG elapsed = tick - renderer->last_tick;
            if (elapsed < interval) {
                renderer->wait_ticks = interval - elapsed;
                return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x03, 0x03, 0);
            }
        }
    }
    UINT width = 0;
    UINT height = 0;
    const CATALYST_RESULT size = renderer->surface.get_framebuffer_size(renderer->surface.context, &width, &height);
    if (size.status != STATUS_CODE_SUCCESS) return callback_result(size, 0x03, 0x04);
    if (width == 0 || height == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x03, 0x05, 0);
    if (width > (UINT) CATALYST_INT_MAX || height > (UINT) CATALYST_INT_MAX) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x03, 0x06, 0);

    const CATALYST_RESULT bind = renderer->surface.make_current(renderer->surface.context);
    if (!status_code_is_success(bind.status)) return callback_result(bind, 0x03, 0x07);
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) return RESULT(STATUS_CODE_ERROR, 0x03, 0x08, gl_error_detail(error));
    if (!renderer->viewport_set || renderer->width != width || renderer->height != height) {
        glViewport(0, 0, (GLsizei) width, (GLsizei) height);
        error = glGetError();
        if (error != GL_NO_ERROR) return RESULT(STATUS_CODE_ERROR, 0x03, 0x09, gl_error_detail(error));
        renderer->width = width;
        renderer->height = height;
        renderer->viewport_set = TRUE;
    }
    if (renderer->callbacks.frame_start != 0) {
        const CATALYST_RESULT start = renderer->callbacks.frame_start(renderer->callbacks.context, width, height);
        if (!status_code_is_success(start.status)) return callback_result(start, 0x03, 0x0A);
    }

    clear_color(color);
    error = glGetError();
    if (error != GL_NO_ERROR) return RESULT(STATUS_CODE_ERROR, 0x03, 0x0B, gl_error_detail(error));
    if (renderer->callbacks.draw_layers != 0) {
        const CATALYST_RESULT draw = renderer->callbacks.draw_layers(renderer->callbacks.context, width, height);
        if (!status_code_is_success(draw.status)) return callback_result(draw, 0x03, 0x0C);
        error = glGetError();
        if (error != GL_NO_ERROR) return RESULT(STATUS_CODE_ERROR, 0x03, 0x0D, gl_error_detail(error));
    }

    BOOL layerFailed = FALSE;
    for (NUINT index = 0; index < renderer->layer_count; ++index) {
        const OPENGL_LAYER* layer = renderer->layers + index;
        const CATALYST_RESULT draw = layer->draw(layer->context, width, height);
        if (!status_code_is_success(draw.status)) {
            if (renderer->layer_error != 0) renderer->layer_error(renderer->layer_error_context, layer, draw);
            if (status_code_is_fatal(draw.status)) return callback_result(draw, 0x03, 0x12);
            layerFailed = TRUE;
        }
        error = glGetError();
        while (error != GL_NO_ERROR) {
            if (gl_error_is_fatal(error)) {
                const RESULT fatal(STATUS_CODE_FATAL, 0x03, 0x14, gl_error_detail(error));
                if (renderer->layer_error != 0) renderer->layer_error(renderer->layer_error_context, layer, fatal);
                return fatal;
            }
            layerFailed = TRUE;
            if (renderer->layer_error != 0) renderer->layer_error(renderer->layer_error_context, layer, RESULT(STATUS_CODE_ERROR, 0x03, 0x13, gl_error_detail(error)));
            error = glGetError();
        }
    }

    const CATALYST_RESULT present = renderer->surface.present(renderer->surface.context);
    if (present.status != STATUS_CODE_SUCCESS) return callback_result(present, 0x03, 0x0E);
    if (frequency != 0) record_frame(renderer, tick, frequency);

    if (!renderer->presented) {
        renderer->presented = TRUE;
        if (renderer->callbacks.first_present != 0) {
            const CATALYST_RESULT first = renderer->callbacks.first_present(renderer->callbacks.context, width, height);
            if (!status_code_is_success(first.status)) return callback_result(first, 0x03, 0x0F);
        }
    }
    if (renderer->callbacks.frame_end != 0) {
        const CATALYST_RESULT end = renderer->callbacks.frame_end(renderer->callbacks.context, width, height);
        if (!status_code_is_success(end.status)) return callback_result(end, 0x03, 0x10);
    }
    if (layerFailed) return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x03, 0x15, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x11, 0);
}
