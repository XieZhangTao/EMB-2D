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
 * @brief  blend one RGB565 source pixel over a target pixel
 * @param  hwSource: source color
 * @param  phwTarget: target pixel updated in place
 * @param  chAlpha: source blend weight, 0..255
 * @note   In exact mode, each channel is rounded from
 *         (source * chAlpha + target * (255 - chAlpha)) / 255.
 *         A weight of 0 leaves the target unchanged; 255 copies the source.
 * @note   In fast mode, chAlpha is rounded to a weight of 0..32. One
 *         multiplication blends all three channels, with reduced alpha precision.
 * @note   In exact mode without division, the shift-add identity produces
 *         identical pixels. The largest channel numerator is 16192, so the
 *         packed channel halves cannot carry into each other.
 */
static inline
void emb_2d_rgb565_pixel_blend(emb_2d_color_t  hwSource,
                               emb_2d_color_t *phwTarget,
                               uint8_t         chAlpha)
{
    if(chAlpha == 0U)
    {
        return;
    }

    if(chAlpha == 255U)
    {
        *phwTarget = hwSource;
        return;
    }

    uint32_t wSource   = (uint32_t)hwSource;
    uint32_t wTarget   = (uint32_t)*phwTarget;

#if EMB_2D_RGB565_BLEND_FAST
    uint32_t wAlpha     = ((uint32_t)chAlpha + 4U) >> 3;
    uint32_t wSourceRGB = (wSource | (wSource << 16)) & EMB_2D_RGB565_BLEND_MASK;
    uint32_t wTargetRGB = (wTarget | (wTarget << 16)) & EMB_2D_RGB565_BLEND_MASK;

    /* target * 32 + (source - target) * alpha, with unsigned wraparound. */
    uint32_t wRGB = (wTargetRGB << 5)
                  + (wSourceRGB - wTargetRGB) * wAlpha
                  + EMB_2D_RGB565_BLEND_ROUND;

    wRGB = (wRGB >> 5) & EMB_2D_RGB565_BLEND_MASK;
    *phwTarget = (emb_2d_color_t)(wRGB | (wRGB >> 16));
#else
    uint32_t wAlpha    = chAlpha;
    uint32_t wInverse  = 255U - wAlpha;

#if !EMB_2D_BLEND_USE_DIVISION
    /* Pack R in the low half and B in the high half. */
    uint32_t wSourceRB = ((wSource >> 11) & 0x001FU) | ((wSource & 0x001FU) << 16);
    uint32_t wTargetRB = ((wTarget >> 11) & 0x001FU) | ((wTarget & 0x001FU) << 16);
    uint32_t wSourceG  = (wSource >> 5) & 0x003FU;
    uint32_t wTargetG  = (wTarget >> 5) & 0x003FU;

    wSourceG |= wSourceG << 16;
    wTargetG |= wTargetG << 16;

    uint32_t wRB = wSourceRB * wAlpha + wTargetRB * wInverse + 0x007F007FU;
    uint32_t wG  = wSourceG  * wAlpha + wTargetG  * wInverse + 0x007F007FU;

    /* Divide both halves by 255 without allowing them to interact. */
    wRB += ((wRB >> 8) & 0x00FF00FFU) + 0x00010001U;
    wG  += ((wG  >> 8) & 0x00FF00FFU) + 0x00010001U;
    wRB  = (wRB >> 8) & 0x00FF00FFU;
    wG   = (wG  >> 8) & 0x00FF00FFU;

    *phwTarget = (emb_2d_color_t)(  ((wRB & 0x001FU) << 11)
                                  | ((wG  & 0x003FU) << 5)
                                  |  (wRB >> 16));
#else
    uint32_t wRed   = (((wSource >> 11) & 0x1FU) * wAlpha
                    + ((wTarget >> 11) & 0x1FU) * wInverse + 127U) / 255U;
    uint32_t wGreen = (((wSource >> 5) & 0x3FU) * wAlpha
                    + ((wTarget >> 5) & 0x3FU) * wInverse + 127U) / 255U;
    uint32_t wBlue  = ((wSource & 0x1FU) * wAlpha
                    + (wTarget & 0x1FU) * wInverse + 127U) / 255U;

    *phwTarget = (emb_2d_color_t)((wRed << 11) | (wGreen << 5) | wBlue);
#endif
#endif
}

/**
 * @brief  blend a span of RGB565 pixels with one source color and weight
 * @param  phwTarget: first target pixel in the span, updated in place
 * @param  hwCount:   number of pixels
 * @param  hwSource:  source color
 * @param  chAlpha:   source blend weight, 0..255
 * @note   Produces the same pixels as calling
 *         emb_2d_rgb565_pixel_blend() for each target pixel. The source
 *         channel contribution and rounding term are constant across the
 *         span, so they are computed once and reused.
 */
static inline
void emb_2d_rgb565_span_blend_solid(emb_2d_color_t *phwTarget,
                                    uint16_t        hwCount,
                                    emb_2d_color_t  hwSource,
                                    uint8_t         chAlpha)
{
    if(chAlpha == 0U)
    {
        return;
    }

    if(chAlpha == 255U)
    {
        for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
        {
            phwTarget[hwIndex] = hwSource;
        }
        return;
    }

    uint32_t wSource  = (uint32_t)hwSource;

#if EMB_2D_RGB565_BLEND_FAST
    uint32_t wAlpha      = ((uint32_t)chAlpha + 4U) >> 3;
    uint32_t wInverse    = 32U - wAlpha;
    uint32_t wSourceRGB  = (wSource | (wSource << 16)) & EMB_2D_RGB565_BLEND_MASK;
    uint32_t wSourceRGBA = wSourceRGB * wAlpha + EMB_2D_RGB565_BLEND_ROUND;

    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
    {
        uint32_t wTarget    = (uint32_t)phwTarget[hwIndex];
        uint32_t wTargetRGB = (wTarget | (wTarget << 16)) & EMB_2D_RGB565_BLEND_MASK;
        uint32_t wRGB       = wSourceRGBA + wTargetRGB * wInverse;

        wRGB = (wRGB >> 5) & EMB_2D_RGB565_BLEND_MASK;
        phwTarget[hwIndex] = (emb_2d_color_t)(wRGB | (wRGB >> 16));
    }
#else
    uint32_t wAlpha   = chAlpha;
    uint32_t wInverse = 255U - wAlpha;

#if !EMB_2D_BLEND_USE_DIVISION
    uint32_t wSourceRB = ((wSource >> 11) & 0x001FU) | ((wSource & 0x001FU) << 16);
    uint32_t wSourceG  = (wSource >> 5) & 0x003FU;

    wSourceG |= wSourceG << 16;

    /* Precompute the source contribution and rounding term. */
    uint32_t wSourceRBA = wSourceRB * wAlpha + 0x007F007FU;
    uint32_t wSourceGA  = wSourceG  * wAlpha + 0x007F007FU;

    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
    {
        uint32_t wTarget   = (uint32_t)phwTarget[hwIndex];
        uint32_t wTargetRB = ((wTarget >> 11) & 0x001FU) | ((wTarget & 0x001FU) << 16);
        uint32_t wTargetG  = (wTarget >> 5) & 0x003FU;

        wTargetG |= wTargetG << 16;

        uint32_t wRB = wSourceRBA + wTargetRB * wInverse;
        uint32_t wG  = wSourceGA  + wTargetG  * wInverse;

        wRB += ((wRB >> 8) & 0x00FF00FFU) + 0x00010001U;
        wG  += ((wG  >> 8) & 0x00FF00FFU) + 0x00010001U;
        wRB  = (wRB >> 8) & 0x00FF00FFU;
        wG   = (wG  >> 8) & 0x00FF00FFU;

        phwTarget[hwIndex] = (emb_2d_color_t)(  ((wRB & 0x001FU) << 11)
                                              | ((wG  & 0x003FU) << 5)
                                              |  (wRB >> 16));
    }
#else
    uint32_t wRedA   = ((wSource >> 11) & 0x1FU) * wAlpha + 127U;
    uint32_t wGreenA = ((wSource >> 5)  & 0x3FU) * wAlpha + 127U;
    uint32_t wBlueA  =  (wSource        & 0x1FU) * wAlpha + 127U;

    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
    {
        uint32_t wTarget = (uint32_t)phwTarget[hwIndex];
        uint32_t wRed    = (wRedA   + ((wTarget >> 11) & 0x1FU) * wInverse) / 255U;
        uint32_t wGreen  = (wGreenA + ((wTarget >> 5)  & 0x3FU) * wInverse) / 255U;
        uint32_t wBlue   = (wBlueA  + ( wTarget        & 0x1FU) * wInverse) / 255U;

        phwTarget[hwIndex] = (emb_2d_color_t)((wRed << 11) | (wGreen << 5) | wBlue);
    }
#endif
#endif
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_BLEND_H */
