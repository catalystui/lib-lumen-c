# LUMRDLIB API Reference

**Header (C):** `lumrdlib.h`\
**Header (C++):** `lumrdlib.hpp`\
**Namespace (C++):** `catalyst`\
**Library:** `lumrd`\
**Dependencies:** [CATALYST and CATCVLIB](https://github.com/catalystui/lib-core-c)

## Usage Notes

Lumen writes prepared visual output into a caller-owned buffer and passes it to a surface connector. Lumen performs no allocation, native window operations, or thread dispatch. The caller keeps the target and storage valid and synchronizes access until use is complete. Initialize or rebind the target instead of changing its fields directly.

## Summary

- **Macros:** [`LUMRDLIB_API`](#lumrdlib_api)
- **Types:** [`LUMRDLIB_PIXEL`](#lumrdlib_pixel), [`LUMRDLIB_COLOR`](#lumrdlib_color), [`LUMRDLIB_TARGET`](#lumrdlib_target), [`LUMRDLIB_PRESENT`](#lumrdlib_present)
- **Functions:** [`lumrd_pixel_from_hex`](#lumrd_pixel_from_hex), [`lumrd_pixel_from_packed`](#lumrd_pixel_from_packed), [`lumrd_pixel_lerp`](#lumrd_pixel_lerp), [`lumrd_color_rgba`](#lumrd_color_rgba), [`lumrd_color_from_pixel`](#lumrd_color_from_pixel), [`lumrd_color_to_pixel`](#lumrd_color_to_pixel), [`lumrd_color_lerp`](#lumrd_color_lerp), [`lumrd_target_init`](#lumrd_target_init), [`lumrd_target_clear`](#lumrd_target_clear), [`lumrd_target_fill`](#lumrd_target_fill), [`lumrd_target_present`](#lumrd_target_present)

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

### LUMRDLIB_COLOR

A value with four normalized channels. Its components describe the same channel space as a byte pixel; conversion does not apply gamma, calculate coverage, or blend pixels.

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

**Fields:**\
`red`, `green`, `blue`, `alpha`: Each channel is between zero and one.

```c
typedef struct LUMRDLIB_COLOR {
    CATALYST_SINGLE red;
    CATALYST_SINGLE green;
    CATALYST_SINGLE blue;
    CATALYST_SINGLE alpha;
} LUMRDLIB_COLOR;
```

**C++:** `RENDER_COLOR`.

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

### lumrd_pixel_from_hex

Read six or eight ASCII hex digits, case-insensitive, with an optional leading `#`; channel order is RGB or RGBA, with alpha 255 when omitted. The caller supplies readable, terminated UTF-8 and a writable pixel. Failure leaves the pixel unchanged. No allocation, prefix `0x`, or surrounding whitespace.

```c
CATALYST_RESULT lumrd_pixel_from_hex(CATALYST_UTF8 hex, LUMRDLIB_PIXEL* pixel);
```

**Context:** `0x03`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x83030100` | `ERROR_MALFORMED_INPUT` | Wrong number of color digits | — |
| `0xSS0302DD` | CATCVLIB status | Decode digits | CATCVLIB detail |
| `0x00030300` | `SUCCESS` | Write pixel | — |

**C++:** `render_pixel_from_hex`.

### lumrd_pixel_from_packed

Interpret `value` as `0xRRGGBBAA` when `include_alpha` is true; otherwise use the low 24 bits as `0xRRGGBB` and set alpha to 255. Numeric significance is independent of byte order.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

```c
LUMRDLIB_PIXEL lumrd_pixel_from_packed(CATALYST_UINT value, CATALYST_BOOL include_alpha);
```

**C++:** `render_pixel_from_packed`.

### lumrd_pixel_lerp

Interpolate each corresponding byte channel independently, including alpha. Clamp a non-NaN fraction to [0, 1] and truncate each computed channel toward zero. This is straight channel interpolation, not source-over composition.

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
LUMRDLIB_PIXEL lumrd_pixel_lerp(LUMRDLIB_PIXEL first, LUMRDLIB_PIXEL second, CATALYST_SINGLE fraction);
```

**C++:** `render_pixel_lerp`.

### lumrd_color_rgba

Clamp each non-NaN input channel independently to [0, 1].

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
LUMRDLIB_COLOR lumrd_color_rgba(CATALYST_SINGLE red, CATALYST_SINGLE green, CATALYST_SINGLE blue, CATALYST_SINGLE alpha);
```

**C++:** `render_color_rgba`.

### lumrd_color_from_pixel

Divide each byte channel by 255 in the supported single-precision representation. For normalized hexadecimal input, parse a byte pixel first and convert it here.

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
LUMRDLIB_COLOR lumrd_color_from_pixel(LUMRDLIB_PIXEL pixel);
```

**C++:** `render_color_from_pixel`.

### lumrd_color_to_pixel

Multiply each normalized [0, 1] channel by 255 in the single-precision representation, then round to the closest byte. Exactly halfway values use the even byte.

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
LUMRDLIB_PIXEL lumrd_color_to_pixel(LUMRDLIB_COLOR color);
```

**C++:** `render_color_to_pixel`.

### lumrd_color_lerp

Interpolate normalized channels independently. Clamp a non-NaN fraction to [0, 1], returning the exact first or second color at its respective endpoint.

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
LUMRDLIB_COLOR lumrd_color_lerp(LUMRDLIB_COLOR first, LUMRDLIB_COLOR second, CATALYST_SINGLE fraction);
```

**C++:** `render_color_lerp`.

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
