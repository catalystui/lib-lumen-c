#ifndef LUMRDLIB_H
#define LUMRDLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(LUMRDLIB_EXPORTS)
        #define LUMRDLIB_API __declspec(dllexport)
    #elif defined(LUMRDLIB_USE_DLL)
        #define LUMRDLIB_API __declspec(dllimport)
    #else
        #define LUMRDLIB_API
    #endif
#else
    #define LUMRDLIB_API
#endif

/** Stores four eight-bit red, green, blue, and alpha channels. */
typedef struct LUMRDLIB_PIXEL {
    CATALYST_BYTE red;
    CATALYST_BYTE green;
    CATALYST_BYTE blue;
    CATALYST_BYTE alpha;
} LUMRDLIB_PIXEL;

#if CATALYST_SUPPORTS_SINGLE
/** Stores four normalized red, green, blue, and alpha channels. */
typedef struct LUMRDLIB_COLOR {
    CATALYST_SINGLE red;
    CATALYST_SINGLE green;
    CATALYST_SINGLE blue;
    CATALYST_SINGLE alpha;
} LUMRDLIB_COLOR;
#endif

/** Describes a borrowed top-left-origin visual render target. */
typedef struct LUMRDLIB_TARGET {
    LUMRDLIB_PIXEL* pixels;
    CATALYST_NUINT width;
    CATALYST_NUINT height;
    CATALYST_NUINT row_stride;
} LUMRDLIB_TARGET;

/** Consumes a nonempty rendered target synchronously. */
typedef CATALYST_RESULT (*LUMRDLIB_PRESENT)(void* context, const LUMRDLIB_TARGET* target);

/** Parse a terminated RGB or RGBA hexadecimal color with an optional number sign. */
LUMRDLIB_API CATALYST_RESULT lumrd_pixel_from_hex(CATALYST_UTF8 hex, LUMRDLIB_PIXEL* pixel);

#if CATALYST_SUPPORTS_32BIT
/** Unpack the low RGB bytes or all RGBA bytes of a numeric color value. */
LUMRDLIB_API LUMRDLIB_PIXEL lumrd_pixel_from_packed(CATALYST_UINT value, CATALYST_BOOL include_alpha);
#endif

#if CATALYST_SUPPORTS_SINGLE
/** Interpolate four byte channels with a clamped fraction and truncation. */
LUMRDLIB_API LUMRDLIB_PIXEL lumrd_pixel_lerp(LUMRDLIB_PIXEL first, LUMRDLIB_PIXEL second, CATALYST_SINGLE fraction);

/** Construct a normalized color by clamping its supplied channels to zero through one. */
LUMRDLIB_API LUMRDLIB_COLOR lumrd_color_rgba(CATALYST_SINGLE red, CATALYST_SINGLE green, CATALYST_SINGLE blue, CATALYST_SINGLE alpha);

/** Normalize a byte pixel's four channels to zero through one. */
LUMRDLIB_API LUMRDLIB_COLOR lumrd_color_from_pixel(LUMRDLIB_PIXEL pixel);

/** Quantize a normalized color to a byte pixel with midpoint ties rounded to even. */
LUMRDLIB_API LUMRDLIB_PIXEL lumrd_color_to_pixel(LUMRDLIB_COLOR color);

/** Interpolate four normalized color channels with a clamped fraction. */
LUMRDLIB_API LUMRDLIB_COLOR lumrd_color_lerp(LUMRDLIB_COLOR first, LUMRDLIB_COLOR second, CATALYST_SINGLE fraction);
#endif

/** Bind a caller-owned pixel buffer to a target without modifying the buffer. */
LUMRDLIB_API CATALYST_RESULT lumrd_target_init(LUMRDLIB_TARGET* target, LUMRDLIB_PIXEL* pixels, CATALYST_NUINT pixel_capacity, CATALYST_NUINT width, CATALYST_NUINT height, CATALYST_NUINT row_stride);

/** Replace each visible pixel with the supplied color. */
LUMRDLIB_API void lumrd_target_clear(LUMRDLIB_TARGET* target, LUMRDLIB_PIXEL color);

/** Replace the visible intersection of a rectangle with the supplied color. */
LUMRDLIB_API void lumrd_target_fill(LUMRDLIB_TARGET* target, CATALYST_NUINT x, CATALYST_NUINT y, CATALYST_NUINT width, CATALYST_NUINT height, LUMRDLIB_PIXEL color);

/** Deliver the rendered pixels to a caller-provided surface connector. */
LUMRDLIB_API CATALYST_RESULT lumrd_target_present(const LUMRDLIB_TARGET* target, LUMRDLIB_PRESENT present, void* context);

#ifdef __cplusplus
}
#endif
#endif
