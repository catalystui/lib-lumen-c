#ifndef LUMRDLIB_HPP
#define LUMRDLIB_HPP
#include "catalyst.hpp"
#include "lumrdlib.h"

namespace catalyst {

/** Stores four eight-bit red, green, blue, and alpha channels. */
typedef ::LUMRDLIB_PIXEL RENDER_PIXEL;

#if CATALYST_SUPPORTS_SINGLE
/** Stores four normalized red, green, blue, and alpha channels. */
typedef ::LUMRDLIB_COLOR RENDER_COLOR;
#endif

/** Describes a borrowed top-left-origin visual render target. */
typedef ::LUMRDLIB_TARGET RENDER_TARGET;

/** Consumes a nonempty rendered target synchronously. */
typedef ::LUMRDLIB_PRESENT RENDER_PRESENT;

/** Parse a terminated RGB or RGBA hexadecimal color with an optional number sign. */
inline RESULT render_pixel_from_hex(UTF8 hex, RENDER_PIXEL* pixel) {
    return ::lumrd_pixel_from_hex(hex, pixel);
}

#if CATALYST_SUPPORTS_32BIT
/** Unpack the low RGB bytes or all RGBA bytes of a numeric color value. */
inline RENDER_PIXEL render_pixel_from_packed(UINT value, BOOL include_alpha) {
    return ::lumrd_pixel_from_packed(value, include_alpha);
}
#endif

#if CATALYST_SUPPORTS_SINGLE
/** Interpolate four byte channels with a clamped fraction and truncation. */
inline RENDER_PIXEL render_pixel_lerp(RENDER_PIXEL first, RENDER_PIXEL second, SINGLE fraction) {
    return ::lumrd_pixel_lerp(first, second, fraction);
}

/** Construct a normalized color by clamping its supplied channels to zero through one. */
inline RENDER_COLOR render_color_rgba(SINGLE red, SINGLE green, SINGLE blue, SINGLE alpha) {
    return ::lumrd_color_rgba(red, green, blue, alpha);
}

/** Normalize a byte pixel's four channels to zero through one. */
inline RENDER_COLOR render_color_from_pixel(RENDER_PIXEL pixel) {
    return ::lumrd_color_from_pixel(pixel);
}

/** Quantize a normalized color to a byte pixel with midpoint ties rounded to even. */
inline RENDER_PIXEL render_color_to_pixel(RENDER_COLOR color) {
    return ::lumrd_color_to_pixel(color);
}

/** Interpolate four normalized color channels with a clamped fraction. */
inline RENDER_COLOR render_color_lerp(RENDER_COLOR first, RENDER_COLOR second, SINGLE fraction) {
    return ::lumrd_color_lerp(first, second, fraction);
}
#endif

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
