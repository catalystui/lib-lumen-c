#include "lumrdlib.hpp"
#include "catcvlib.h"

using namespace catalyst;

CATALYST_RESULT lumrd_pixel_from_hex(CATALYST_UTF8 hex, LUMRDLIB_PIXEL* pixel) {
    const UTF8 digits = *hex == (UTF8_CODE_UNIT) 0x23 ? hex + 1 : hex;
    BYTE length = 0;
    while (length < (BYTE) 9 && digits[length] != (UTF8_CODE_UNIT) 0) ++length;
    if (length != (BYTE) 6 && length != (BYTE) 8) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 0x01, 0);
    BYTE bytes[4];
    NUINT produced;
    const CATALYST_RESULT result = catcv_hex_to_bytes(digits, bytes, (NUINT) 4, &produced);
    if (!status_code_is_success(result.status)) return RESULT(result.status, 0x03, 0x02, result.detail);
    const RENDER_PIXEL parsed = { bytes[0], bytes[1], bytes[2], produced == (NUINT) 4 ? bytes[3] : (BYTE) 0xFF };
    *pixel = parsed;
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x03, 0);
}

#if CATALYST_SUPPORTS_32BIT
LUMRDLIB_PIXEL lumrd_pixel_from_packed(CATALYST_UINT value, CATALYST_BOOL include_alpha) {
    const UINT mask = (UINT) 0xFF;
    if (include_alpha) {
        const RENDER_PIXEL pixel = { (BYTE) (value >> 24), (BYTE) ((value >> 16) & mask), (BYTE) ((value >> 8) & mask), (BYTE) (value & mask) };
        return pixel;
    }
    const RENDER_PIXEL pixel = { (BYTE) ((value >> 16) & mask), (BYTE) ((value >> 8) & mask), (BYTE) (value & mask), (BYTE) 0xFF };
    return pixel;
}
#endif

#if CATALYST_SUPPORTS_SINGLE
static SINGLE clamp_channel(SINGLE value) {
    if (value < (SINGLE) 0) return (SINGLE) 0;
    if (value > (SINGLE) 1) return (SINGLE) 1;
    return value;
}

static SINGLE lerp_channel(SINGLE first, SINGLE second, SINGLE fraction) {
    return first + (second - first) * fraction;
}

static BYTE quantize_channel(SINGLE channel) {
    const SINGLE scaled = channel * (SINGLE) 255;
    const BYTE whole = (BYTE) scaled;
    const SINGLE fraction = scaled - (SINGLE) whole;
    return fraction > (SINGLE) 0.5f || (fraction == (SINGLE) 0.5f && (whole & (BYTE) 1) != 0) ? (BYTE) (whole + (BYTE) 1) : whole;
}

LUMRDLIB_PIXEL lumrd_pixel_lerp(LUMRDLIB_PIXEL first, LUMRDLIB_PIXEL second, CATALYST_SINGLE fraction) {
    const SINGLE t = clamp_channel(fraction);
    const RENDER_PIXEL pixel = {
        (BYTE) lerp_channel((SINGLE) first.red, (SINGLE) second.red, t),
        (BYTE) lerp_channel((SINGLE) first.green, (SINGLE) second.green, t),
        (BYTE) lerp_channel((SINGLE) first.blue, (SINGLE) second.blue, t),
        (BYTE) lerp_channel((SINGLE) first.alpha, (SINGLE) second.alpha, t)
    };
    return pixel;
}

LUMRDLIB_COLOR lumrd_color_rgba(CATALYST_SINGLE red, CATALYST_SINGLE green, CATALYST_SINGLE blue, CATALYST_SINGLE alpha) {
    const RENDER_COLOR color = { clamp_channel(red), clamp_channel(green), clamp_channel(blue), clamp_channel(alpha) };
    return color;
}

LUMRDLIB_COLOR lumrd_color_from_pixel(LUMRDLIB_PIXEL pixel) {
    const SINGLE scale = (SINGLE) 255;
    const RENDER_COLOR color = { (SINGLE) pixel.red / scale, (SINGLE) pixel.green / scale, (SINGLE) pixel.blue / scale, (SINGLE) pixel.alpha / scale };
    return color;
}

LUMRDLIB_PIXEL lumrd_color_to_pixel(LUMRDLIB_COLOR color) {
    const RENDER_PIXEL pixel = { quantize_channel(color.red), quantize_channel(color.green), quantize_channel(color.blue), quantize_channel(color.alpha) };
    return pixel;
}

LUMRDLIB_COLOR lumrd_color_lerp(LUMRDLIB_COLOR first, LUMRDLIB_COLOR second, CATALYST_SINGLE fraction) {
    const SINGLE t = clamp_channel(fraction);
    if (t == (SINGLE) 0) return first;
    if (t == (SINGLE) 1) return second;
    return lumrd_color_rgba(
        lerp_channel(first.red, second.red, t),
        lerp_channel(first.green, second.green, t),
        lerp_channel(first.blue, second.blue, t),
        lerp_channel(first.alpha, second.alpha, t));
}
#endif

CATALYST_RESULT lumrd_target_init(LUMRDLIB_TARGET* target, LUMRDLIB_PIXEL* pixels, CATALYST_NUINT pixel_capacity, CATALYST_NUINT width, CATALYST_NUINT height, CATALYST_NUINT row_stride) {
    if (width != 0 && height != 0) {
        if (row_stride < width) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x01, 0x01, 5);
        if (height > pixel_capacity / row_stride) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x01, 0x02, 0);
    }
    target->pixels = pixels;
    target->width = width;
    target->height = height;
    target->row_stride = row_stride;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x03, 0);
}

void lumrd_target_clear(LUMRDLIB_TARGET* target, LUMRDLIB_PIXEL color) {
    lumrd_target_fill(target, 0, 0, target->width, target->height, color);
}

void lumrd_target_fill(LUMRDLIB_TARGET* target, CATALYST_NUINT x, CATALYST_NUINT y, CATALYST_NUINT width, CATALYST_NUINT height, LUMRDLIB_PIXEL color) {
    if (x >= target->width || y >= target->height || width == 0 || height == 0) return;
    const NUINT availableWidth = (NUINT) (target->width - x);
    const NUINT availableHeight = (NUINT) (target->height - y);
    const NUINT columns = width < availableWidth ? width : availableWidth;
    const NUINT rows = height < availableHeight ? height : availableHeight;
    const NUINT lastRow = (NUINT) (y + rows);
    for (NUINT row = y; row < lastRow; ++row) {
        RENDER_PIXEL* const start = target->pixels + (NUINT) (row * target->row_stride + x);
        for (NUINT column = 0; column < columns; ++column) {
            start[column] = color;
        }
    }
}

CATALYST_RESULT lumrd_target_present(const LUMRDLIB_TARGET* target, LUMRDLIB_PRESENT present, void* context) {
    if (target->width == 0 || target->height == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x02, 0x01, 0);
    const CATALYST_RESULT result = present(context, target);
    if (result.status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_DEPENDENCY_FAILURE, 0x02, 0x02, result.status);
    return RESULT(result.status, 0x02, 0x03, result.detail);
}
