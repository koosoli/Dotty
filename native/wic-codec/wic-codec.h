#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Process-owned Windows COM + registered Blood runtime thread required.
 * Input, output and metadata pointers are caller-owned, disjoint, immutable
 * throughout each call; no pointers retained. No paths or disk access.
 * Status 0 invalid/error, 1 supported original-size native pixels/encode,
 * 2 native resample or pinned-sRGB JPEG colour transform (geometry exact,
 * pixels may differ from prior Skia), 3 unsupported source profile/framing,
 * 4 explicit native-quality permission absent (conversion only). Raw pixels
 * status2 is valid but approximate; caller may decline it.
 * On failure, *length=0; output bytes/width/height unchanged.
 * Encoded bytes never promised identical to prior Skia; alpha straight PNG
 * rounding may differ <=1 in supported measured fixture families.
 */
uint32_t dotty_native_image_pixels(const uint8_t* data,size_t n,uint8_t* output,size_t cap,uint32_t* width,uint32_t* height,size_t* length);
/* mode 0 full,1 square,2 wide; edge 0 no resize or 256/640/1280.
 * format 0 PNG,1 JPEG; preview 1 PNG full,width cap1280,edge0.
 * permit_resample = trusted app-side explicit native quality permission,
 * not a page or remote parameter; both opaque and transparent native resize
 * use a bounded premultiplied BGRA Lanczos3 filter. Consent also covers the
 * standard sRGB JPEG conversion. PNG output preserves alpha; JPEG is black
 * composited as in the original renderer and must be explicitly chosen.
 */
uint32_t dotty_native_image_convert(const uint8_t* data,size_t n,uint32_t mode,uint32_t edge,uint32_t format,uint32_t preview,uint32_t permit_resample,uint8_t* output,size_t cap,uint32_t* width,uint32_t* height,size_t* length);
#ifdef __cplusplus
}
#endif
