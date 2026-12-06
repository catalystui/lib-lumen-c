#ifndef LUMRDLIB_HPP
#define LUMRDLIB_HPP
#include "catalyst.hpp"
#include "lumrdlib.h"

namespace catalyst {

/** Stores four eight-bit red, green, blue, and alpha channels. */
typedef ::LUMRDLIB_PIXEL RENDER_PIXEL;

/** Describes a borrowed top-left-origin visual render target. */
typedef ::LUMRDLIB_TARGET RENDER_TARGET;

/** Consumes a nonempty rendered target synchronously. */
typedef ::LUMRDLIB_PRESENT RENDER_PRESENT;

/** Bind a caller-owned pixel buffer to a target without modifying the buffer. */
inline RESULT render_target_init(RENDER_TARGET* target, RENDER_PIXEL* pixels, NUINT pixel_capacity, NUINT width, NUINT height, NUINT row_stride) {
    return ::lumrd_target_init(target, pixels, pixel_capacity, width, height, row_stride);
}

/** Replace each visible pixel with the supplied color. */
inline void render_target_clear(RENDER_TARGET* target, RENDER_PIXEL color) {
    ::lumrd_target_clear(target, color);
}

/** Replace the visible intersection of a rectangle with the supplied color. */
inline void render_target_fill(RENDER_TARGET* target, NUINT x, NUINT y, NUINT width, NUINT height, RENDER_PIXEL color) {
    ::lumrd_target_fill(target, x, y, width, height, color);
}

/** Deliver the rendered pixels to a caller-provided surface connector. */
inline RESULT render_target_present(const RENDER_TARGET* target, RENDER_PRESENT present, void* context) {
    return ::lumrd_target_present(target, present, context);
}

}
#endif
