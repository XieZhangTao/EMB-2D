/****************************************************************************
*  Copyright 2025 xzt (Email:genuine2001@163.com)                           *
*                                                                           *
*  Licensed under the Apache License, Version 2.0 (the "License");          *
*  you may not use this file except in compliance with the License.         *
*  You may obtain a copy of the License at                                  *
*                                                                           *
*     http://www.apache.org/licenses/LICENSE-2.0                            *
*                                                                           *
*  Unless required by applicable law or agreed to in writing, software      *
*  distributed under the License is distributed on an "AS IS" BASIS,        *
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. *
*  See the License for the specific language governing permissions and      *
*  limitations under the License.                                           *
*                                                                           *
****************************************************************************/

#ifndef EMB_2D_BLEND_H
#define EMB_2D_BLEND_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_color.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/* Scale used by the three-way RGB565 blend of fill, ring and target colors.
   The three integer weights sum to 255^3, and each weighted channel sum fits
   in uint32_t. */
#define EMB_2D_BLEND_SCALE_255_CUBED    0xFD02FFU

/* Packed B, R and G start at bits 0, 11 and 21, with room for a /32 weight. */
#define EMB_2D_RGB565_BLEND_MASK       0x07E0F81FU
#define EMB_2D_RGB565_BLEND_ROUND      0x02008010U

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  divide an unsigned numerator by 255
 * @note   The shift-add form is exact for wValue < 65535.
 *         Add 127 to the numerator before calling to round to nearest.
 */
static inline
uint32_t emb_2d_div255(uint32_t wValue)
{
#if EMB_2D_BLEND_USE_DIVISION
    return wValue / 255U;
#else
    return (wValue + (wValue >> 8) + 1U) >> 8;
#endif
}

/**
 * @brief  multiply coverage and opacity, then divide by 255
 * @param  chCoverage: coverage value, 0..255
 * @param  chOpacity:  opacity value, 0..255
 * @return combined alpha, rounded to the nearest integer, 0..255
 */
static inline
uint8_t emb_2d_alpha_mul(uint8_t chCoverage, uint8_t chOpacity)
{
#if !EMB_2D_BLEND_USE_DIVISION
    uint32_t wValue = (uint32_t)chCoverage * chOpacity + 127U;

    return (uint8_t)((wValue + (wValue >> 8) + 1U) >> 8);
#else
    return (uint8_t)(((uint32_t)chCoverage * chOpacity + 127U) / 255U);
#endif
}

/**
 * @brief  Blend one source color over consecutive target pixels.
 * @param  ptTarget: first pixel to update in place
 * @param  hwCount:  number of pixels, 1 for a single pixel
 * @param  tSource:  source color in the configured pixel format
 * @param  chAlpha:  source weight, 0 leaves the target unchanged, 255 copies
 * @note   RGB565 uses 0..32 weights in fast mode and 0..255 in exact mode.
 *         A span shares the source contribution and rounding term.
 */
static inline
void emb_2d_rgb_blend(emb_2d_color_t *ptTarget,
                      uint16_t        hwCount,
                      emb_2d_color_t  tSource,
                      uint8_t         chAlpha)
{
    if(0U == chAlpha || 0U == hwCount)
    {
        return;
    }

#if EMB_2D_COLOR_FORMAT == 16
    if(255U != chAlpha)
    {
        uint32_t wSource = (uint32_t)tSource;

#if EMB_2D_RGB565_BLEND_FAST
        uint32_t wAlpha     = ((uint32_t)chAlpha + 4U) >> 3;
        uint32_t wSourceRGB = (wSource | (wSource << 16)) & EMB_2D_RGB565_BLEND_MASK;
        uint32_t wInverse    = 32U - wAlpha;
        uint32_t wSourceRGBA = wSourceRGB * wAlpha + EMB_2D_RGB565_BLEND_ROUND;
        emb_2d_color_t *ptEnd = ptTarget + hwCount;
        do
        {
            uint32_t wTarget    = (uint32_t)*ptTarget;
            uint32_t wTargetRGB = (wTarget | (wTarget << 16)) & EMB_2D_RGB565_BLEND_MASK;
            uint32_t wRGB       = wSourceRGBA + wTargetRGB * wInverse;

            wRGB = (wRGB >> 5) & EMB_2D_RGB565_BLEND_MASK;
            *ptTarget++ = (emb_2d_color_t)(wRGB | (wRGB >> 16));
        } while(ptTarget != ptEnd);
#else
        uint32_t wAlpha   = chAlpha;
        uint32_t wInverse = 255U - wAlpha;

#if !EMB_2D_BLEND_USE_DIVISION
        /* Pack R and B into independent 16-bit halves for the shift-add division. */
        uint32_t wSourceRB = ((wSource >> 11) & 0x001FU) | ((wSource & 0x001FU) << 16);
        uint32_t wSourceG  = (wSource >> 5) & 0x003FU;

        wSourceG |= wSourceG << 16;

        /* Precompute the source contribution and rounding term. */
        uint32_t wSourceRBA = wSourceRB * wAlpha + 0x007F007FU;
        uint32_t wSourceGA  = wSourceG  * wAlpha + 0x007F007FU;

        for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
        {
            uint32_t wTarget   = (uint32_t)ptTarget[hwIndex];
            uint32_t wTargetRB = ((wTarget >> 11) & 0x001FU) | ((wTarget & 0x001FU) << 16);
            uint32_t wTargetG  = (wTarget >> 5) & 0x003FU;

            wTargetG |= wTargetG << 16;

            uint32_t wRB = wSourceRBA + wTargetRB * wInverse;
            uint32_t wG  = wSourceGA  + wTargetG  * wInverse;

            wRB += ((wRB >> 8) & 0x00FF00FFU) + 0x00010001U;
            wG  += ((wG  >> 8) & 0x00FF00FFU) + 0x00010001U;
            wRB  = (wRB >> 8) & 0x00FF00FFU;
            wG   = (wG  >> 8) & 0x00FF00FFU;

            ptTarget[hwIndex] = (emb_2d_color_t)(  ((wRB & 0x001FU) << 11)
                                                  | ((wG  & 0x003FU) << 5)
                                                  |  (wRB >> 16));
        }
#else
        uint32_t wRedA   = ((wSource >> 11) & 0x1FU) * wAlpha + 127U;
        uint32_t wGreenA = ((wSource >> 5)  & 0x3FU) * wAlpha + 127U;
        uint32_t wBlueA  =  (wSource        & 0x1FU) * wAlpha + 127U;

        for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
        {
            uint32_t wTarget = (uint32_t)ptTarget[hwIndex];
            uint32_t wRed    = (wRedA   + ((wTarget >> 11) & 0x1FU) * wInverse) / 255U;
            uint32_t wGreen  = (wGreenA + ((wTarget >> 5)  & 0x3FU) * wInverse) / 255U;
            uint32_t wBlue   = (wBlueA  + ( wTarget        & 0x1FU) * wInverse) / 255U;

            ptTarget[hwIndex] = EMB_2D_RGB565_PACK(wRed, wGreen, wBlue);
        }
#endif
#endif
    }
    else
    {
        if(hwCount & 1U)
        {
            *ptTarget++ = tSource;
        }

        /* Copy four pairs per iteration. A pair may be only halfword-aligned. */
        uint32_t wPair  = (uint32_t)tSource | ((uint32_t)tSource << 16);
        uint32_t wPairs = hwCount >> 1;
        while(wPairs >= 4U)
        {
            memcpy(ptTarget,     &wPair, sizeof(wPair));
            memcpy(ptTarget + 2, &wPair, sizeof(wPair));
            memcpy(ptTarget + 4, &wPair, sizeof(wPair));
            memcpy(ptTarget + 6, &wPair, sizeof(wPair));
            ptTarget += 8;
            wPairs -= 4U;
        }
        while(wPairs-- > 0U)
        {
            memcpy(ptTarget, &wPair, sizeof(wPair));
            ptTarget += 2;
        }
    }
#else
    /* TODO: Implement alpha blending for other color formats.
       For now, any nonzero alpha copies the source color. */
#endif
}

/* Keep single-pixel blending small enough for ARMCC 5 to inline in hot loops. */
static inline
void emb_2d_rgb_blend_pixel(emb_2d_color_t *ptTarget,
                            emb_2d_color_t  tSource,
                            uint8_t         chAlpha)
{
#if EMB_2D_COLOR_FORMAT == 16 && EMB_2D_RGB565_BLEND_FAST
    if(0U == chAlpha)
    {
        return;
    }
    if(255U == chAlpha)
    {
        *ptTarget = tSource;
        return;
    }

    uint32_t wAlpha     = ((uint32_t)chAlpha + 4U) >> 3;
    uint32_t wSource    = (uint32_t)tSource;
    uint32_t wSourceRGB = (wSource | (wSource << 16)) & EMB_2D_RGB565_BLEND_MASK;
    uint32_t wTarget    = (uint32_t)*ptTarget;
    uint32_t wTargetRGB = (wTarget | (wTarget << 16)) & EMB_2D_RGB565_BLEND_MASK;
    uint32_t wRGB = (wTargetRGB << 5)
                  + (wSourceRGB - wTargetRGB) * wAlpha
                  + EMB_2D_RGB565_BLEND_ROUND;

    wRGB = (wRGB >> 5) & EMB_2D_RGB565_BLEND_MASK;
    *ptTarget = (emb_2d_color_t)(wRGB | (wRGB >> 16));
#else
    emb_2d_rgb_blend(ptTarget, 1U, tSource, chAlpha);
#endif
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_BLEND_H */
