# LUMRDLIB API Reference

**Header (C):** `lumrdlib.h`\
**Header (C++):** `lumrdlib.hpp`\
**Namespace (C++):** `catalyst`\
**Library:** `lumrd`\
**Dependencies:** [CATALYST](https://github.com/catalystui/lib-core-c)

## Usage Notes

Lumen writes prepared visual output into a caller-owned buffer and passes it to a surface connector. Lumen performs no allocation, native window operations, or thread dispatch. The caller keeps the target and storage valid and synchronizes access until use is complete. Initialize or rebind the target instead of changing its fields directly.

## Summary

- **Macros:** [`LUMRDLIB_API`](#lumrdlib_api)
- **Types:** [`LUMRDLIB_PIXEL`](#lumrdlib_pixel), [`LUMRDLIB_TARGET`](#lumrdlib_target), [`LUMRDLIB_PRESENT`](#lumrdlib_present)
- **Functions:** [`lumrd_target_init`](#lumrd_target_init), [`lumrd_target_clear`](#lumrd_target_clear), [`lumrd_target_fill`](#lumrd_target_fill), [`lumrd_target_present`](#lumrd_target_present)

## Macros

### LUMRDLIB_API

Declares Win32 shared-library import or export. The build supplies the appropriate definitions for shared linkage; static consumers leave them unset.

## Types

### LUMRDLIB_PIXEL

A value with four eight-bit channels. Solid fills replace all channels; no blending or color-space conversion is performed.

**Fields:**\
`red`, `green`, `blue`, `alpha`: Each channel ranges from zero through 255. The field values, not the in-memory structure representation, are the portable color contract.

```c
typedef struct LUMRDLIB_PIXEL {
    CATALYST_BYTE red;
    CATALYST_BYTE green;
    CATALYST_BYTE blue;
    CATALYST_BYTE alpha;
} LUMRDLIB_PIXEL;
```

**C++:** `RENDER_PIXEL`.

### LUMRDLIB_TARGET

A rectangular view of borrowed storage. The upper-left visible pixel is at (0, 0); increasing x moves right and increasing y moves down.

**Fields:**\
`pixels`: Caller-owned array, writable for clear and fill.\
`width`, `height`: Visible extent in pixels. Either may be zero.\
`row_stride`: Number of pixel elements between successive row starts.

```c
typedef struct LUMRDLIB_TARGET {
    LUMRDLIB_PIXEL* pixels;
    CATALYST_NUINT width;
    CATALYST_NUINT height;
    CATALYST_NUINT row_stride;
} LUMRDLIB_TARGET;
```

**C++:** `RENDER_TARGET`.

### LUMRDLIB_PRESENT

The synchronous surface connector used to consume a nonempty target. Its first argument is the original opaque context and its second argument is the read-only target. The connector may read visible pixels and must not retain the target or change the target or its pixels. Return a Core Result reporting delivery to the surface.

```c
typedef CATALYST_RESULT (*LUMRDLIB_PRESENT)(void* context, const LUMRDLIB_TARGET* target);
```

**C++:** `RENDER_PRESENT`.

## Functions

### lumrd_target_init

```c
CATALYST_RESULT lumrd_target_init(LUMRDLIB_TARGET* target, LUMRDLIB_PIXEL* pixels, CATALYST_NUINT pixel_capacity, CATALYST_NUINT width, CATALYST_NUINT height, CATALYST_NUINT row_stride);
```

Bind pixel storage without reading or writing it. If validation fails, the target remains unchanged. An empty target can have no storage. The binding accepts only whole physical rows, including padding in the last row.

**Parameters:**\
`target`: Writable target, separate from the pixels.\
`pixels`: Writable array of at least `pixel_capacity` elements, or null for an empty target.\
`pixel_capacity`: Accessible element count, in pixels rather than bytes.\
`width`: Visible width, in pixels.\
`height`: Visible height, in pixels.\
`row_stride`: Physical row stride, in pixels. Must be at least the visible width for a nonempty target.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81010105` | `ERROR_INVALID_ARGUMENT` | Validate row stride | Argument 5: `row_stride` |
| `0x90010200` | `ERROR_BUFFER_OVERFLOW` | Validate physical extent against capacity | — |
| `0x00010300` | `SUCCESS` | Target bound | — |

**C++:** `render_target_init`.

### lumrd_target_clear

```c
void lumrd_target_clear(LUMRDLIB_TARGET* target, LUMRDLIB_PIXEL color);
```

Replace visible pixels with a solid color; row padding and empty targets are untouched.

**Parameters:**\
`target`: Writable initialized target.\
`color`: All four replacement channel values.

**C++:** `render_target_clear`.

### lumrd_target_fill

```c
void lumrd_target_fill(LUMRDLIB_TARGET* target, CATALYST_NUINT x, CATALYST_NUINT y, CATALYST_NUINT width, CATALYST_NUINT height, LUMRDLIB_PIXEL color);
```

Replace pixels inside a rectangle, clipped to the right and bottom target edges. A zero extent or an origin outside the target changes nothing. Rectangle extents may exceed the target; endpoint addition is not required. Row padding remains untouched.

**Parameters:**\
`target`: Writable initialized target.\
`x`: Zero-based horizontal origin in pixels.\
`y`: Zero-based vertical origin in pixels.\
`width`: Horizontal extent in pixels.\
`height`: Vertical extent in pixels.\
`color`: All four replacement channel values.

**C++:** `render_target_fill`.

### lumrd_target_present

```c
CATALYST_RESULT lumrd_target_present(const LUMRDLIB_TARGET* target, LUMRDLIB_PRESENT present, void* context);
```

Invoke a synchronous surface connector once for a nonempty target. If the connector fails, the software buffer remains valid; the connector defines what was delivered.

**Parameters:**\
`target`: Readable initialized target; visible pixels must already be initialized for a nonempty delivery.\
`present`: Non-null surface connector, even if the target is empty.\
`context`: Caller-provided pointer forwarded unchanged; may be null.

**Context:** `0x02`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01020100` | `SUCCESS_NOOP` | Skip empty target | — |
| `0x8A020281` | `ERROR_DEPENDENCY_FAILURE` | Connector reports an argument error | Connector's `ERROR_INVALID_ARGUMENT` code, not this function's argument index |
| `0xSS0203DD` | Connector's status | Invoke connector | Connector's detail |

**C++:** `render_target_present`.
