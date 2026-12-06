#include "lumrdlib.hpp"

using namespace catalyst;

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
