/* Picture effects: what the CPU prepares and the GPU shader reads. Shared by both. */
#ifndef GFX_FX_H
#define GFX_FX_H
#define FX_STAGES 8
#define FX_LUTS 8
#define FX_PASSES 14
#define FX_N 33                                   /* colour table is 33x33x33 */
#define FX_LUT_BYTES (FX_N*FX_N*FX_N*8)
#define FX_CB 0x40                                /* constants follow the image descriptor */
#define FX_LUT_AT 0x10000
#define FX_BANK 0x240000
enum { ST_END, ST_LUT, ST_GRAIN, ST_VIGNETTE, ST_BORDER };
enum { FXF_HDR=1, FXF_BGR=2 };
/* what a pass does with the pixels around each pixel; LO_ passes make a small blurred copy that later ones use */
enum { NB_NONE, NB_LUMA, NB_UNSHARP, NB_CAS, NB_CA, NB_FXAA, NB_SURF, NB_EMBOSS, NB_DEBAND, NB_HDR, NB_SBLOOM, NB_GBLOOM, NB_BLUR, NB_CLARITY, NB_TILT, LO_SBH, LO_SBV, LO_GH, LO_GV };
enum { FB_IMG, FB_A, FB_B, FB_C, FB_D };          /* the screen, two full-size copies, two small ones */
typedef struct { unsigned type, lut; float p[10]; } fx_stage;
typedef struct { unsigned w, h, flags, n; float iw, ih, time, mix; unsigned lut_lo, lut_hi, src, dst; unsigned src_lo, src_hi, dst_lo, dst_hi, low_lo, low_hi, sw, sh, lw, lh, ls, op; float q[8]; fx_stage s[FX_STAGES]; unsigned hud, hx, hy, hs; unsigned ov_lo, ov_hi, ow, oh; } fx_cb;   /* ov: a picture to lay over the frame, red first, already multiplied by its alpha; ow 0: none */   /* hud: up to 6 letters, 4 bits each, first one highest; hs: size of one dot */
#endif
