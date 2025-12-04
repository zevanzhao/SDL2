// Copyright 2021 ZHAO Ya-Fan <yafanzhao@163.com>
// Copyright 2016 Adrien Descamps
// Distributed under GPL V3 License
#include <msa.h>
#include "MSAUtils.h"

#define LOAD_SI128 __msa_ld_b
#define SAVE_SI128 __msa_st_b

#define CLAMPU8_PACK(R_16_1, R_16_2, R_8)      \
  R_16_1 = __msa_maxi_s_h((v8i16) R_16_1, 0);  \
  R_16_2 = __msa_maxi_s_h((v8i16) R_16_2, 0);  \
  R_16_1 = (v8i16) __msa_sat_u_h((v8u16) R_16_1, 7);  \
  R_16_2 = (v8i16) __msa_sat_u_h((v8u16) R_16_2, 7);  \
  R_8  = (v8i16) __msa_pckev_b((v16i8) R_16_2, (v16i8) R_16_1);  \

#define UV2RGB_16(U,V,R1,G1,B1,R2,G2,B2) \
  r_tmp = __msa_mulv_h((v8i16) V, __msa_fill_h(param->v_r_factor));		\
  g_tmp = __msa_addv_h(__msa_mulv_h((v8i16) U, __msa_fill_h(param->u_g_factor)), \
		       __msa_mulv_h((v8i16) V, __msa_fill_h(param->v_g_factor))); \
  b_tmp = __msa_mulv_h((v8i16) U, __msa_fill_h(param->u_b_factor));		\
  R1 = __msa_ilvr_h(r_tmp, r_tmp); \
  G1 = __msa_ilvr_h(g_tmp, g_tmp); \
  B1 = __msa_ilvr_h(b_tmp, b_tmp); \
  R2 = __msa_ilvl_h(r_tmp, r_tmp); \
  G2 = __msa_ilvl_h(g_tmp, g_tmp); \
  B2 = __msa_ilvl_h(b_tmp, b_tmp); \

#define ADD_Y2RGB_16(Y1,Y2,R1,G1,B1,R2,G2,B2) \
  Y1 = __msa_mulv_h(__msa_subv_h(Y1, __msa_fill_h(param->y_shift)), __msa_fill_h(param->y_factor)); \
  Y2 = __msa_mulv_h(__msa_subv_h(Y2, __msa_fill_h(param->y_shift)), __msa_fill_h(param->y_factor)); \
  R1 = __msa_srai_h(__msa_addv_h(R1, Y1), PRECISION); \
  G1 = __msa_srai_h(__msa_addv_h(G1, Y1), PRECISION); \
  B1 = __msa_srai_h(__msa_addv_h(B1, Y1), PRECISION); \
  R2 = __msa_srai_h(__msa_addv_h(R2, Y2), PRECISION); \
  G2 = __msa_srai_h(__msa_addv_h(G2, Y2), PRECISION); \
  B2 = __msa_srai_h(__msa_addv_h(B2, Y2), PRECISION); \

#define PACK_RGB565_32(R1, R2, G1, G2, B1, B2, RGB1, RGB2, RGB3, RGB4) \
{ \
	v8i16 tmp1, tmp2, tmp3, tmp4; \
	v8i16 red_mask = __msa_fill_h((short)0xF800); \
	RGB1 = (v16i8) __msa_and_v((v16u8) __msa_ilvr_b( (v16i8) R1, __msa_fill_b(0)), (v16u8) red_mask); \
	RGB2 = (v16i8) __msa_and_v((v16u8) __msa_ilvl_b( (v16i8) R1, __msa_fill_b(0)), (v16u8) red_mask); \
	RGB3 = (v16i8) __msa_and_v((v16u8) __msa_ilvr_b( (v16i8) R2, __msa_fill_b(0)), (v16u8) red_mask); \
	RGB4 = (v16i8) __msa_and_v((v16u8) __msa_ilvl_b( (v16i8) R2, __msa_fill_b(0)), (v16u8) red_mask); \
	tmp1 = __msa_slli_h(__msa_srai_h((v8i16) __msa_ilvr_b( __msa_fill_b(0), (v16i8) G1), 2), 5); \
	tmp2 = __msa_slli_h(__msa_srai_h((v8i16) __msa_ilvl_b( __msa_fill_b(0), (v16i8) G1), 2), 5); \
	tmp3 = __msa_slli_h(__msa_srai_h((v8i16) __msa_ilvr_b( __msa_fill_b(0), (v16i8) G2), 2), 5); \
	tmp4 = __msa_slli_h(__msa_srai_h((v8i16) __msa_ilvl_b( __msa_fill_b(0), (v16i8) G2), 2), 5); \
	RGB1 = (v16i8) __msa_or_v((v16u8) RGB1, (v16u8) tmp1);					\
	RGB2 = (v16i8) __msa_or_v((v16u8) RGB2, (v16u8) tmp2); \
	RGB3 = (v16i8) __msa_or_v((v16u8) RGB3, (v16u8) tmp3); \
	RGB4 = (v16i8) __msa_or_v((v16u8) RGB4, (v16u8) tmp4); \
	tmp1 = __msa_srai_h((v8i16) __msa_ilvr_b(__msa_fill_b(0), (v16i8) B1), 3);	\
	tmp2 = __msa_srai_h((v8i16) __msa_ilvl_b(__msa_fill_b(0), (v16i8) B1), 3);	\
	tmp3 = __msa_srai_h((v8i16) __msa_ilvr_b(__msa_fill_b(0), (v16i8) B2), 3);	\
	tmp4 = __msa_srai_h((v8i16) __msa_ilvl_b(__msa_fill_b(0), (v16i8) B2), 3);	\
	RGB1 = (v16i8) __msa_or_v((v16u8) RGB1, (v16u8) tmp1); \
	RGB2 = (v16i8) __msa_or_v((v16u8) RGB2, (v16u8) tmp2); \
	RGB3 = (v16i8) __msa_or_v((v16u8) RGB3, (v16u8) tmp3); \
	RGB4 = (v16i8) __msa_or_v((v16u8) RGB4, (v16u8) tmp4); \
}

#define PACK_RGB24_32(R1, R2, G1, G2, B1, B2, RGB1, RGB2, RGB3, RGB4, RGB5, RGB6) \
  RGB1 = __msa_vshf_b(filter1_1, (v16i8) G1, (v16i8) R1);				\
  RGB1 = __msa_vshf_b(filter1_2, (v16i8) B1, (v16i8) RGB1);	\
  RGB2 = __msa_vshf_b(filter2_1, (v16i8) G1, (v16i8) R1);	\
  RGB2 = __msa_vshf_b(filter2_2, (v16i8) B1, (v16i8) RGB2);	\
  RGB3 = __msa_vshf_b(filter3_1, (v16i8) G1, (v16i8) R1);	\
  RGB3 = __msa_vshf_b(filter3_2, (v16i8) B1, (v16i8) RGB3);	\
  RGB4 = __msa_vshf_b(filter1_1, (v16i8) G2, (v16i8) R2);	\
  RGB4 = __msa_vshf_b(filter1_2, (v16i8) B2, (v16i8) RGB4);	\
  RGB5 = __msa_vshf_b(filter2_1, (v16i8) G2, (v16i8) R2);	\
  RGB5 = __msa_vshf_b(filter2_2, (v16i8) B2, (v16i8) RGB5);	\
  RGB6 = __msa_vshf_b(filter3_1, (v16i8) G2, (v16i8) R2);	\
  RGB6 = __msa_vshf_b(filter3_2, (v16i8) B2, (v16i8) RGB6);	\

#define PACK_RGBA_32(R1, R2, G1, G2, B1, B2, A1, A2, RGB1, RGB2, RGB3, RGB4, RGB5, RGB6, RGB7, RGB8) \
{ \
 v16i8 lo_ab, hi_ab, lo_gr, hi_gr;	\
 						\
 lo_ab = __msa_ilvr_b((v16i8) B1, (v16i8) A1 );	\
 hi_ab = __msa_ilvl_b((v16i8) B1, (v16i8) A1 );	\
 lo_gr = __msa_ilvr_b((v16i8) R1, (v16i8) G1 );	\
 hi_gr = __msa_ilvl_b((v16i8) R1, (v16i8) G1 );	\
 RGB1 = (v16i8) __msa_ilvr_h((v8i16) lo_gr, (v8i16) lo_ab);	\
 RGB2 = (v16i8) __msa_ilvl_h((v8i16) lo_gr, (v8i16) lo_ab);	\
 RGB3 = (v16i8) __msa_ilvr_h((v8i16) hi_gr, (v8i16) hi_ab);	\
 RGB4 = (v16i8) __msa_ilvl_h((v8i16) hi_gr, (v8i16) hi_ab );	\
 								\
 lo_ab = __msa_ilvr_b((v16i8) B2, (v16i8) A2);	\
 hi_ab = __msa_ilvl_b((v16i8) B2, (v16i8) A2);	\
 lo_gr = __msa_ilvr_b((v16i8) R2, (v16i8) G2);	\
 hi_gr = __msa_ilvl_b((v16i8) R2, (v16i8) G2);	\
 RGB5 = (v16i8) __msa_ilvr_h((v8i16) lo_gr, (v8i16) lo_ab);	\
 RGB6 = (v16i8) __msa_ilvl_h((v8i16) lo_gr, (v8i16) lo_ab);	\
 RGB7 = (v16i8) __msa_ilvr_h((v8i16) hi_gr, (v8i16) hi_ab);	\
 RGB8 = (v16i8) __msa_ilvl_h((v8i16) hi_gr, (v8i16) hi_ab);	\
}

#if RGB_FORMAT == RGB_FORMAT_RGB565

#define PACK_PIXEL \
	v16i8 rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8; \
	\
	PACK_RGB565_32(r_8_11, r_8_12, g_8_11, g_8_12, b_8_11, b_8_12, rgb_1, rgb_2, rgb_3, rgb_4) \
	\
	PACK_RGB565_32(r_8_21, r_8_22, g_8_21, g_8_22, b_8_21, b_8_22, rgb_5, rgb_6, rgb_7, rgb_8) \

#elif RGB_FORMAT == RGB_FORMAT_RGB24

#define PACK_PIXEL \
	v16i8 rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6; \
	v16i8 rgb_7, rgb_8, rgb_9, rgb_10, rgb_11, rgb_12; \
	\
	PACK_RGB24_32(r_8_11, r_8_12, g_8_11, g_8_12, b_8_11, b_8_12, rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6) \
	\
	PACK_RGB24_32(r_8_21, r_8_22, g_8_21, g_8_22, b_8_21, b_8_22, rgb_7, rgb_8, rgb_9, rgb_10, rgb_11, rgb_12) \

#elif RGB_FORMAT == RGB_FORMAT_RGBA

#define PACK_PIXEL \
	v16i8 rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8; \
	v16i8 rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16; \
	v16i8 a = __msa_fill_b((char)0xFF); \
	\
	PACK_RGBA_32(r_8_11, r_8_12, g_8_11, g_8_12, b_8_11, b_8_12, a, a, rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8) \
	\
	PACK_RGBA_32(r_8_21, r_8_22, g_8_21, g_8_22, b_8_21, b_8_22, a, a, rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16) \

#elif RGB_FORMAT == RGB_FORMAT_BGRA

#define PACK_PIXEL \
	v16i8 rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8; \
	v16i8 rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16; \
	v16i8 a = __msa_fill_b((char)0xFF); \
	\
	PACK_RGBA_32(b_8_11, b_8_12, g_8_11, g_8_12, r_8_11, r_8_12, a, a, rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8) \
	\
	PACK_RGBA_32(b_8_21, b_8_22, g_8_21, g_8_22, r_8_21, r_8_22, a, a, rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16) \

#elif RGB_FORMAT == RGB_FORMAT_ARGB

#define PACK_PIXEL \
	v16i8 rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8; \
	v16i8 rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16; \
	v16i8 a = __msa_fill_b((char)0xFF); \
	\
	PACK_RGBA_32(a, a, r_8_11, r_8_12, g_8_11, g_8_12, b_8_11, b_8_12, rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8) \
	\
	PACK_RGBA_32(a, a, r_8_21, r_8_22, g_8_21, g_8_22, b_8_21, b_8_22, rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16) \

#elif RGB_FORMAT == RGB_FORMAT_ABGR

#define PACK_PIXEL \
	v16i8 rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8; \
	v16i8 rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16; \
	v16i8 a = __msa_fill_b((char)0xFF); \
	\
	PACK_RGBA_32(a, a, b_8_11, b_8_12, g_8_11, g_8_12, r_8_11, r_8_12, rgb_1, rgb_2, rgb_3, rgb_4, rgb_5, rgb_6, rgb_7, rgb_8) \
	\
	PACK_RGBA_32(a, a, b_8_21, b_8_22, g_8_21, g_8_22, r_8_21, r_8_22, rgb_9, rgb_10, rgb_11, rgb_12, rgb_13, rgb_14, rgb_15, rgb_16) \

#else
#error PACK_PIXEL unimplemented
#endif

#if RGB_FORMAT == RGB_FORMAT_RGB565

#define SAVE_LINE1 \
    SAVE_SI128(rgb_1, (v16i8*)(rgb_ptr1), 0);	  \
    SAVE_SI128(rgb_2, (v16i8*)(rgb_ptr1+16), 0);  \
    SAVE_SI128(rgb_3, (v16i8*)(rgb_ptr1+32), 0);  \
    SAVE_SI128(rgb_4, (v16i8*)(rgb_ptr1+48), 0);  \

#define SAVE_LINE2 \
    SAVE_SI128(rgb_5, (v16i8*)(rgb_ptr2), 0);	  \
    SAVE_SI128(rgb_6, (v16i8*)(rgb_ptr2+16), 0);  \
    SAVE_SI128(rgb_7, (v16i8*)(rgb_ptr2+32), 0);  \
    SAVE_SI128(rgb_8, (v16i8*)(rgb_ptr2+48), 0);  \

#elif RGB_FORMAT == RGB_FORMAT_RGB24

#define SAVE_LINE1 \
  SAVE_SI128(rgb_1, (v16i8*)(rgb_ptr1), 0);	  \
  SAVE_SI128(rgb_2, (v16i8*)(rgb_ptr1+16), 0);	  \
  SAVE_SI128(rgb_3, (v16i8*)(rgb_ptr1+32), 0);	  \
  SAVE_SI128(rgb_4, (v16i8*)(rgb_ptr1+48), 0);	  \
  SAVE_SI128(rgb_5, (v16i8*)(rgb_ptr1+64), 0);	  \
  SAVE_SI128(rgb_6, (v16i8*)(rgb_ptr1+80), 0);	  \

#define SAVE_LINE2 \
  SAVE_SI128(rgb_7, (v16i8*)(rgb_ptr2), 0);	  \
  SAVE_SI128(rgb_8, (v16i8*)(rgb_ptr2+16), 0);	  \
  SAVE_SI128(rgb_9, (v16i8*)(rgb_ptr2+32), 0);	  \
  SAVE_SI128(rgb_10, (v16i8*)(rgb_ptr2+48), 0);	  \
  SAVE_SI128(rgb_11, (v16i8*)(rgb_ptr2+64), 0);	  \
  SAVE_SI128(rgb_12, (v16i8*)(rgb_ptr2+80), 0);	  \

#elif RGB_FORMAT == RGB_FORMAT_RGBA || RGB_FORMAT == RGB_FORMAT_BGRA || \
      RGB_FORMAT == RGB_FORMAT_ARGB || RGB_FORMAT == RGB_FORMAT_ABGR

#define SAVE_LINE1 \
  SAVE_SI128(rgb_1, (v16i8*)(rgb_ptr1), 0);	  \
  SAVE_SI128(rgb_2, (v16i8*)(rgb_ptr1+16), 0);	  \
  SAVE_SI128(rgb_3, (v16i8*)(rgb_ptr1+32),  0);	  \
  SAVE_SI128(rgb_4, (v16i8*)(rgb_ptr1+48), 0);	  \
  SAVE_SI128(rgb_5, (v16i8*)(rgb_ptr1+64),  0);	  \
  SAVE_SI128(rgb_6, (v16i8*)(rgb_ptr1+80), 0);	  \
  SAVE_SI128(rgb_7, (v16i8*)(rgb_ptr1+96),  0);	  \
  SAVE_SI128(rgb_8, (v16i8*)(rgb_ptr1+112), 0);	  \

#define SAVE_LINE2 \
  SAVE_SI128(rgb_9,(v16i8*)(rgb_ptr2), 0);	   \
  SAVE_SI128(rgb_10, (v16i8*)(rgb_ptr2+16), 0);	   \
  SAVE_SI128(rgb_11, (v16i8*)(rgb_ptr2+32), 0);	   \
  SAVE_SI128(rgb_12, (v16i8*)(rgb_ptr2+48), 0);	   \
  SAVE_SI128(rgb_13, (v16i8*)(rgb_ptr2+64), 0);	   \
  SAVE_SI128(rgb_14, (v16i8*)(rgb_ptr2+80), 0);	   \
  SAVE_SI128(rgb_15, (v16i8*)(rgb_ptr2+96), 0);	   \
  SAVE_SI128(rgb_16, (v16i8*)(rgb_ptr2+112), 0);   \

#else
#error SAVE_LINE unimplemented
#endif

#if YUV_FORMAT == YUV_FORMAT_420

#define READ_Y(y_ptr) \
  y = LOAD_SI128((const v16i8*)(y_ptr), 0);	\

#define READ_UV	\
  u = LOAD_SI128((const v16i8*)(u_ptr), 0);      \
  v = LOAD_SI128((const v16i8*)(v_ptr), 0);	 \

#elif YUV_FORMAT == YUV_FORMAT_422

#define READ_Y(y_ptr) \
{ \
	v16i8 y1, y2; \
	y1 = LOAD_SI128((const v16i8*)(y_ptr), 0); \
	y2 = LOAD_SI128((const v16i8*)(y_ptr+16), 0); \
	y = __msa_pckev_b(y2, y1); \
}

#define READ_UV	\
{ \
	v16i8 u1, u2, u3, u4, v1, v2, v3, v4; \
	u1 = LOAD_SI128((const v16i8*)(u_ptr), 0); \
	u2 = LOAD_SI128((const v16i8*)(u_ptr+16), 0); \
	u3 = LOAD_SI128((const v16i8*)(u_ptr+32), 0); \
	u4 = LOAD_SI128((const v16i8*)(u_ptr+48), 0); \
	u1 = __msa_pckev_b(u2, u1); \
        u3 = __msa_pckev_b(u4, u3); \
	u = (v16i8) __msa_pckev_b((v16i8) u3, (v16i8) u1);	\
	v1 = LOAD_SI128((const v16i8*)(v_ptr), 0); \
	v2 = LOAD_SI128((const v16i8*)(v_ptr+16), 0); \
	v3 = LOAD_SI128((const v16i8*)(v_ptr+32), 0); \
	v4 = LOAD_SI128((const v16i8*)(v_ptr+48), 0); \
	v1 = __msa_pckev_b(v2, v1);		      \
        v3 = __msa_pckev_b(v4, v3); \
	v = (v16i8) __msa_pckev_b((v16i8) v3, (v16i8) v1); \
}

#elif YUV_FORMAT == YUV_FORMAT_NV12

#define READ_Y(y_ptr) \
  y = LOAD_SI128((const v16i8*)(y_ptr), 0);	\

#define READ_UV	\
{ \
	v16i8 u1, u2, v1, v2; \
	u1 = LOAD_SI128((const v16i8*)(u_ptr), 0); \
	u2 = LOAD_SI128((const v16i8*)(u_ptr+16), 0); \
	u = __msa_pckev_b(u2, u1); \
	v1 = LOAD_SI128((const v16i8*)(v_ptr), 0); \
	v2 = LOAD_SI128((const v16i8*)(v_ptr+16), 0); \
	v = __msa_pckev_b(v2, v1); \
}

#else
#error READ_UV unimplemented
#endif

#define YUV2RGB_32 \
	v16i8 y, u, v;  \
	v8i16 r_tmp, g_tmp, b_tmp;			      \
	v8i16 r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2; \
	v8i16 r_uv_16_1, g_uv_16_1, b_uv_16_1, r_uv_16_2, g_uv_16_2, b_uv_16_2; \
	v8i16 y_16_1, y_16_2; \
	v8i16 u_16, v_16;  \
	v8i16 r_8_11, g_8_11, b_8_11, r_8_21, g_8_21, b_8_21;	\
	v8i16 r_8_12, g_8_12, b_8_12, r_8_22, g_8_22, b_8_22;	\
	\
	READ_UV \
	\
	/* process first 16 pixels of first line */   \
	u_16 = (v8i16) __msa_ilvr_b(__msa_fill_b(0), u);	    \
        v_16 = (v8i16) __msa_ilvr_b(__msa_fill_b(0), v);		\
        u_16 = __msa_subv_h(u_16, __msa_fill_h(128)); \
        v_16 = __msa_subv_h(v_16, __msa_fill_h(128));  \
	\
	UV2RGB_16(u_16, v_16, r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2) \
	r_uv_16_1=r_16_1; g_uv_16_1=g_16_1; b_uv_16_1=b_16_1; \
	r_uv_16_2=r_16_2; g_uv_16_2=g_16_2; b_uv_16_2=b_16_2; \
	\
	READ_Y(y_ptr1) \
	y_16_1 = (v8i16) __msa_ilvr_b(__msa_fill_b(0), y);	    \
	y_16_2 = (v8i16) __msa_ilvl_b(__msa_fill_b(0), y);	    \
	\
	ADD_Y2RGB_16(y_16_1, y_16_2, r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2) \
	\
	CLAMPU8_PACK(r_16_1, r_16_2, r_8_11)				\
	CLAMPU8_PACK(g_16_1, g_16_2, g_8_11)				\
	CLAMPU8_PACK(b_16_1, b_16_2, b_8_11)				\
									\
	/* process first 16 pixels of second line */\
	r_16_1=r_uv_16_1; g_16_1=g_uv_16_1; b_16_1=b_uv_16_1; \
	r_16_2=r_uv_16_2; g_16_2=g_uv_16_2; b_16_2=b_uv_16_2; \
	\
	READ_Y(y_ptr2) \
	y_16_1 = (v8i16) __msa_ilvr_b(__msa_fill_b(0), y);	    \
	y_16_2 = (v8i16) __msa_ilvl_b(__msa_fill_b(0), y);	    \
	\
	ADD_Y2RGB_16(y_16_1, y_16_2, r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2) \
	\
	CLAMPU8_PACK(r_16_1, r_16_2, r_8_21)				\
	CLAMPU8_PACK(g_16_1, g_16_2, g_8_21)				\
	CLAMPU8_PACK(b_16_1, b_16_2, b_8_21)				\
	\
	/* process last 16 pixels of first line */  \
	u_16 = (v8i16) __msa_ilvl_b(__msa_fill_b(0), u);       \
	v_16 = (v8i16) __msa_ilvl_b(__msa_fill_b(0), v);       \
	u_16 = __msa_subv_h(u_16, __msa_fill_h(128)); \
	v_16 = __msa_subv_h(v_16, __msa_fill_h(128)); \
									\
	UV2RGB_16(u_16, v_16, r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2) \
	r_uv_16_1=r_16_1; g_uv_16_1=g_16_1; b_uv_16_1=b_16_1; \
	r_uv_16_2=r_16_2; g_uv_16_2=g_16_2; b_uv_16_2=b_16_2; \
	\
	READ_Y(y_ptr1+16*y_pixel_stride) \
	y_16_1 = (v8i16) __msa_ilvr_b(__msa_fill_b(0), y);	    \
	y_16_2 = (v8i16) __msa_ilvl_b(__msa_fill_b(0), y);	    \
	\
	ADD_Y2RGB_16(y_16_1, y_16_2, r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2) \
	\
	CLAMPU8_PACK(r_16_1, r_16_2, r_8_12)				\
	CLAMPU8_PACK(g_16_1, g_16_2, g_8_12)				\
	CLAMPU8_PACK(b_16_1, b_16_2, b_8_12)				\
	\
	/* process last 16 pixels of second line */\
	r_16_1=r_uv_16_1; g_16_1=g_uv_16_1; b_16_1=b_uv_16_1; \
	r_16_2=r_uv_16_2; g_16_2=g_uv_16_2; b_16_2=b_uv_16_2; \
	\
	READ_Y(y_ptr2+16*y_pixel_stride) \
	y_16_1 = (v8i16) __msa_ilvr_b(__msa_fill_b(0), y);	    \
	y_16_2 = (v8i16) __msa_ilvl_b(__msa_fill_b(0), y);		    \
	\
	ADD_Y2RGB_16(y_16_1, y_16_2, r_16_1, g_16_1, b_16_1, r_16_2, g_16_2, b_16_2) \
	\
	CLAMPU8_PACK(r_16_1, r_16_2, r_8_22)				\
	CLAMPU8_PACK(g_16_1, g_16_2, g_8_22)				\
	CLAMPU8_PACK(b_16_1, b_16_2, b_8_22)				\

void MSA_FUNCTION_NAME(uint32_t width, uint32_t height, 
	const uint8_t *Y, const uint8_t *U, const uint8_t *V, uint32_t Y_stride, uint32_t UV_stride, 
	uint8_t *RGB, uint32_t RGB_stride, 
	YCbCrType yuv_type)
{
	const YUV2RGBParam *const param = &(YUV2RGB[yuv_type]);
#if YUV_FORMAT == YUV_FORMAT_420
	const int y_pixel_stride = 1;
	const int uv_pixel_stride = 1;
	const int uv_x_sample_interval = 2;
	const int uv_y_sample_interval = 2;
#elif YUV_FORMAT == YUV_FORMAT_422
	const int y_pixel_stride = 2;
	const int uv_pixel_stride = 4;
	const int uv_x_sample_interval = 2;
	const int uv_y_sample_interval = 1;
#elif YUV_FORMAT == YUV_FORMAT_NV12
	const int y_pixel_stride = 1;
	const int uv_pixel_stride = 2;
	const int uv_x_sample_interval = 2;
	const int uv_y_sample_interval = 2;
#endif
#if RGB_FORMAT == RGB_FORMAT_RGB565
	const int rgb_pixel_stride = 2;
#elif RGB_FORMAT == RGB_FORMAT_RGB24
	const int rgb_pixel_stride = 3;
#elif RGB_FORMAT == RGB_FORMAT_RGBA || RGB_FORMAT == RGB_FORMAT_BGRA || \
      RGB_FORMAT == RGB_FORMAT_ARGB || RGB_FORMAT == RGB_FORMAT_ABGR
	const int rgb_pixel_stride = 4;
#else
#error Unknown RGB pixel size
#endif
	v16i8 filter1_1 = {0, 16, -1, 1, 17, -1, 2, 18, -1, 3, 19, -1, 4, 20, -1, 5} ;
	v16i8 filter1_2 = {0, 1, 16, 3, 4, 17, 6, 7, 18, 9, 10, 19, 12, 13, 20, 15};
	v16i8 filter2_1 = {21, -1, 6, 22, -1, 7, 23, -1, 8, 24, -1, 9, 25, -1, 10, 26}; 
	v16i8 filter2_2 = {0, 21, 2, 3, 22, 5, 6, 23, 8, 9, 24, 11, 12, 25, 14, 15};
	v16i8 filter3_1 = {-1, 11, 27, -1, 12, 28, -1, 13, 29, -1, 14, 30, -1, 15, 31, -1};
	v16i8 filter3_2 = {26, 1, 2, 27, 4, 5, 28, 7, 8, 29, 10, 11, 30, 13, 14, 31};

 if (width >= 32) {
		uint32_t xpos, ypos;
		for(ypos=0; ypos<(height-(uv_y_sample_interval-1)); ypos+=uv_y_sample_interval)
		{
			const uint8_t *y_ptr1=Y+ypos*Y_stride,
				*y_ptr2=Y+(ypos+1)*Y_stride,
				*u_ptr=U+(ypos/uv_y_sample_interval)*UV_stride,
				*v_ptr=V+(ypos/uv_y_sample_interval)*UV_stride;
			
			uint8_t *rgb_ptr1=RGB+ypos*RGB_stride,
				*rgb_ptr2=RGB+(ypos+1)*RGB_stride;
			
			for(xpos=0; xpos<(width-31); xpos+=32)
			{
			  YUV2RGB_32
				{
					PACK_PIXEL
					SAVE_LINE1
					if (uv_y_sample_interval > 1)
					{
						SAVE_LINE2
					}
				}

				y_ptr1+=32*y_pixel_stride;
				y_ptr2+=32*y_pixel_stride;
				u_ptr+=32*uv_pixel_stride/uv_x_sample_interval;
				v_ptr+=32*uv_pixel_stride/uv_x_sample_interval;
				rgb_ptr1+=32*rgb_pixel_stride;
				rgb_ptr2+=32*rgb_pixel_stride;
			}
		}

		/* Catch the last line, if needed */
		if (uv_y_sample_interval == 2 && ypos == (height-1))
		{
			const uint8_t *y_ptr=Y+ypos*Y_stride,
				*u_ptr=U+(ypos/uv_y_sample_interval)*UV_stride,
				*v_ptr=V+(ypos/uv_y_sample_interval)*UV_stride;
			
			uint8_t *rgb_ptr=RGB+ypos*RGB_stride;

			STD_FUNCTION_NAME(width, 1, y_ptr, u_ptr, v_ptr, Y_stride, UV_stride, rgb_ptr, RGB_stride, yuv_type);
		}
	}

	/* Catch the right column, if needed */
	{
		int converted = (width & ~31);
		if (converted != width)
		{
			const uint8_t *y_ptr=Y+converted*y_pixel_stride,
				*u_ptr=U+converted*uv_pixel_stride/uv_x_sample_interval,
				*v_ptr=V+converted*uv_pixel_stride/uv_x_sample_interval;
			
			uint8_t *rgb_ptr=RGB+converted*rgb_pixel_stride;

			STD_FUNCTION_NAME(width-converted, height, y_ptr, u_ptr, v_ptr, Y_stride, UV_stride, rgb_ptr, RGB_stride, yuv_type);
		}
	}
}

#undef LOAD_SI128
#undef SAVE_SI128
#undef MSA_FUNCTION_NAME
#undef STD_FUNCTION_NAME
#undef YUV_FORMAT
#undef RGB_FORMAT
#undef SSE_ALIGNED
#undef UV2RGB_16
#undef ADD_Y2RGB_16
#undef PACK_RGB24_32
#undef PACK_RGBA_32
#undef PACK_PIXEL
#undef SAVE_LINE1
#undef SAVE_LINE2
#undef READ_Y
#undef READ_UV
#undef YUV2RGB_32
