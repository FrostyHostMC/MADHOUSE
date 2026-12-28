/* Picture effects: what the CPU prepares and the GPU shader reads. Shared by both. */
#ifndef GFX_FX_H
#define GFX_FX_H
#define FX_STAGES 8
#define FX_LUTS 4
#define FX_N 33                                   /* colour table is 33x33x33 */
#define FX_LUT_BYTES (FX_N*FX_N*FX_N*8)
#define FX_CB 0x40                                /* constants follow the image descriptor */
#define FX_LUT_AT 0x10000
enum { ST_END, ST_LUT, ST_GRAIN, ST_VIGNETTE, ST_BORDER };
enum { FXF_HDR=1, FXF_BGR=2 };
typedef struct { unsigned type, lut; float p[10]; } fx_stage;
typedef struct { unsigned w, h, flags, n; float iw, ih, time, mix; unsigned lut_lo, lut_hi, pad[2]; fx_stage s[FX_STAGES]; } fx_cb;
#endif
