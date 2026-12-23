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

/*============================ INCLUDES ======================================*/
#include "emb_2d_draw_rect.h"
#include "./mask/emb_2d_mask_rounded_rect.h"
#include "./core/emb_2d_blend.h"
#include "./utility/emb_math.h"

/*============================ MACROS ========================================*/
/* scale of the precomputed solid-ring weights: ring opacity * fill opacity */
#define EMB_2D_RECT_RING_WEIGHT_SCALE    (255U * 255U)

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_color_t tFillColor;
    emb_2d_color_t tRingColor;
    uint8_t        chFillOpacity;
    uint8_t        chRingOpacity;
#if EMB_2D_COLOR_FORMAT == 16
    uint32_t       wFillRed;
    uint32_t       wFillGreen;
    uint32_t       wFillBlue;
    uint32_t       wRingRed;
    uint32_t       wRingGreen;
    uint32_t       wRingBlue;
    uint32_t       wSolidRingRed;
    uint32_t       wSolidRingGreen;
    uint32_t       wSolidRingBlue;
    uint32_t       wSolidRingTarget;
#endif
} emb_2d_draw_rect_ctx_t;

typedef enum {
    EMB_2D_RECT_COVERAGE_NONE,
    EMB_2D_RECT_COVERAGE_PARTIAL,
    EMB_2D_RECT_COVERAGE_FULL
} emb_2d_draw_rect_coverage_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/* a rectangle without area covers no pixel: the "no inner shape" operand */
static const emb_2d_mask_rounded_rect_t s_tEmptyMask = {0};

/*============================ PROTOTYPES ====================================*/
static void emb_2d_draw_rect_expand(const emb_2d_mask_rounded_rect_t *ptShape,
                                          emb_2d_value_t              iAmount,
                                          emb_2d_mask_rounded_rect_t *ptShapeOut);
static void emb_2d_draw_rect_layer(      emb_2d_surface_t           *ptSurface,
                                   const emb_2d_mask_rounded_rect_t *ptOuter,
                                   const emb_2d_mask_rounded_rect_t *ptInner,
                                         emb_2d_color_t              tFillColor,
                                         uint8_t                     chFillOpacity,
                                         emb_2d_color_t              tRingColor,
                                         uint8_t                     chRingOpacity);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  draw a rectangle described by ptDsc into one surface
 * @param  ptSurface: pointer to the surface
 * @param  ptRegion: the rectangle in global screen coordinates
 * @param  ptDsc:    fill, inward border, outward outline and shadow properties
 * @note   Layers are painted in shadow / fill with border / outline order and
 *         each layer is clipped to the surface on its own. Widths, padding and
 *         blur must not be negative. In cache mode every radius, including the
 *         ones grown by outline, shadow width and blur, must be
 *         <= EMB_2D_MASK_CACHE_MAX_RADIUS.
 */
void emb_2d_draw_rect(      emb_2d_surface_t             *ptSurface,
                      const emb_2d_region_t              *ptRegion,
                      const emb_2d_draw_rect_dsc_t       *ptDsc)
{
    emb_assert(NULL != ptSurface && NULL != ptRegion && NULL != ptDsc);
    emb_assert(NULL != ptSurface->ptBuffer);

    if(ptRegion->tSize.iWidth <= 0 || ptRegion->tSize.iHeight <= 0)
    {
        return;
    }

    emb_2d_mask_rounded_rect_t tBody;
    tBody.iLeft   = ptRegion->tLocation.iX;
    tBody.iTop    = ptRegion->tLocation.iY;
    tBody.iRight  = tBody.iLeft + ptRegion->tSize.iWidth;
    tBody.iBottom = tBody.iTop  + ptRegion->tSize.iHeight;
    tBody.iRadius = (emb_2d_value_t)MIN(
                        ptDsc->chRadius,
                        MIN(ptRegion->tSize.iWidth, ptRegion->tSize.iHeight) / 2);

    /* Shadow: the shadow core first, then bands that fade out around it */
    if(0 != ptDsc->chShadowOpacity)
    {
        emb_2d_mask_rounded_rect_t tCore;
        emb_2d_draw_rect_expand(&tBody, ptDsc->chShadowWidth, &tCore);
        tCore.iLeft   += ptDsc->iShadowOffsetX;
        tCore.iRight  += ptDsc->iShadowOffsetX;
        tCore.iTop    += ptDsc->iShadowOffsetY;
        tCore.iBottom += ptDsc->iShadowOffsetY;
        emb_2d_draw_rect_layer(ptSurface, &tCore, &s_tEmptyMask,
                               0, 0,
                               ptDsc->tShadowColor, ptDsc->chShadowOpacity);

        int32_t iBlur  = ptDsc->chShadowBlur;
        int32_t iBands = MIN(iBlur, (int32_t)ptDsc->chShadowOpacity);

        emb_2d_mask_rounded_rect_t tInner = tCore;
        for(int32_t iBand = 1; iBand <= iBands; iBand++)
        {
            emb_2d_value_t iDistance = (emb_2d_value_t)((iBand * iBlur + iBands - 1) / iBands);
            uint8_t chOpacity = (uint8_t)(ptDsc->chShadowOpacity
                                        * (iBlur + 1 - iDistance) / (iBlur + 1));

            emb_2d_mask_rounded_rect_t tOuter;
            emb_2d_draw_rect_expand(&tCore, iDistance, &tOuter);
            emb_2d_draw_rect_layer(ptSurface, &tOuter, &tInner,
                                   0, 0,
                                   ptDsc->tShadowColor, chOpacity);
            tInner = tOuter;
        }
    }

    /* Body: the border is the ring between the body and the body shrunk by
       the border width, the fill is whatever is left inside */
    if(0 != ptDsc->chBorderOpacity && ptDsc->chBorderWidth > 0)
    {
        emb_2d_mask_rounded_rect_t tBorderInner;
        emb_2d_draw_rect_expand(&tBody, -ptDsc->chBorderWidth, &tBorderInner);
        emb_2d_draw_rect_layer(ptSurface, &tBody, &tBorderInner,
                               ptDsc->tFillColor,   ptDsc->chFillOpacity,
                               ptDsc->tBorderColor, ptDsc->chBorderOpacity);
    }
    else
    {
        emb_2d_draw_rect_layer(ptSurface, &tBody, &s_tEmptyMask,
                               ptDsc->tFillColor, ptDsc->chFillOpacity,
                               0, 0);
    }

    /* Outline: the ring outside the body, separated from it by the padding */
    if(0 != ptDsc->chOutlineOpacity && ptDsc->chOutlineWidth > 0)
    {
        emb_2d_mask_rounded_rect_t tOutlineInner;
        emb_2d_mask_rounded_rect_t tOutlineOuter;
        emb_2d_draw_rect_expand(&tBody, ptDsc->chOutlinePadding, &tOutlineInner);
        emb_2d_draw_rect_expand(&tOutlineInner, ptDsc->chOutlineWidth, &tOutlineOuter);
        emb_2d_draw_rect_layer(ptSurface, &tOutlineOuter, &tOutlineInner,
                               0, 0,
                               ptDsc->tOutlineColor, ptDsc->chOutlineOpacity);
    }
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  paint a stretch of fully covered fill pixels
 * @param  ptPixel:   pointer to the first pixel of the stretch
 * @param  hwCount:   number of pixels
 * @param  tColor:    fill color
 * @param  chOpacity: fill opacity
 * @note   Gives the same pixels as blending each one with alpha chOpacity.
 *         RGB565 blends by opacity; other color depths write the color
 *         wherever the opacity is not zero.
 */
static inline
void emb_2d_draw_rect_fill_span(emb_2d_color_t *ptPixel,
                                uint16_t        hwCount,
                                emb_2d_color_t  tColor,
                                uint8_t         chOpacity)
{
#if EMB_2D_COLOR_FORMAT == 16
    emb_2d_rgb565_span_blend_solid(ptPixel, hwCount, tColor, chOpacity);
#else
    if(0 == chOpacity)
    {
        return;
    }
    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
    {
        ptPixel[hwIndex] = tColor;
    }
#endif
}

/**
 * @brief  grow a rounded rectangle on all four sides
 * @param  ptShape:    pointer to the original shape
 * @param  iAmount:    pixels to grow by; a negative value shrinks the shape
 * @param  ptShapeOut: pointer to the resulting shape, may be ptShape itself
 * @note   The radius follows the edges so that the curves stay concentric. A
 *         shape shrunk past its centre ends up empty and covers no pixel.
 */
static void emb_2d_draw_rect_expand(const emb_2d_mask_rounded_rect_t *ptShape,
                                          emb_2d_value_t              iAmount,
                                          emb_2d_mask_rounded_rect_t *ptShapeOut)
{
    ptShapeOut->iLeft   = ptShape->iLeft   - iAmount;
    ptShapeOut->iTop    = ptShape->iTop    - iAmount;
    ptShapeOut->iRight  = ptShape->iRight  + iAmount;
    ptShapeOut->iBottom = ptShape->iBottom + iAmount;
    ptShapeOut->iRadius = (emb_2d_value_t)MAX(0, ptShape->iRadius + iAmount);
}

static inline
void emb_2d_draw_rect_ctx_init(emb_2d_draw_rect_ctx_t *ptCtx,
                               emb_2d_color_t          tFillColor,
                               uint8_t                 chFillOpacity,
                               emb_2d_color_t          tRingColor,
                               uint8_t                 chRingOpacity)
{
    ptCtx->tFillColor    = tFillColor;
    ptCtx->tRingColor    = tRingColor;
    ptCtx->chFillOpacity = chFillOpacity;
    ptCtx->chRingOpacity = chRingOpacity;

#if EMB_2D_COLOR_FORMAT == 16
    ptCtx->wFillRed   = (uint32_t)tFillColor >> 11;
    ptCtx->wFillGreen = ((uint32_t)tFillColor >> 5) & 63U;
    ptCtx->wFillBlue  = (uint32_t)tFillColor & 31U;
    ptCtx->wRingRed   = (uint32_t)tRingColor >> 11;
    ptCtx->wRingGreen = ((uint32_t)tRingColor >> 5) & 63U;
    ptCtx->wRingBlue  = (uint32_t)tRingColor & 31U;

    ptCtx->wSolidRingRed    = 0;
    ptCtx->wSolidRingGreen  = 0;
    ptCtx->wSolidRingBlue   = 0;
    ptCtx->wSolidRingTarget = 0;

    if(0 != chFillOpacity && 0 != chRingOpacity && 255 != chRingOpacity)
    {
        /* Full ring coverage makes all three weights divisible by 255. */
        uint32_t wRing      = (uint32_t)chRingOpacity * 255U;
        uint32_t wFill      = (255U - chRingOpacity) * chFillOpacity;
        uint32_t wHalfScale = EMB_2D_RECT_RING_WEIGHT_SCALE / 2U;
        ptCtx->wSolidRingRed    = ptCtx->wFillRed   * wFill + ptCtx->wRingRed   * wRing + wHalfScale;
        ptCtx->wSolidRingGreen  = ptCtx->wFillGreen * wFill + ptCtx->wRingGreen * wRing + wHalfScale;
        ptCtx->wSolidRingBlue   = ptCtx->wFillBlue  * wFill + ptCtx->wRingBlue  * wRing + wHalfScale;
        ptCtx->wSolidRingTarget = EMB_2D_RECT_RING_WEIGHT_SCALE - wFill - wRing;
    }
#endif
}

#if EMB_2D_COLOR_FORMAT == 16
/**
 * @brief  pack three RGB565 channels into one pixel
 * @param  wRed:   red channel, 0..31
 * @param  wGreen: green channel, 0..63
 * @param  wBlue:  blue channel, 0..31
 * @return the RGB565 pixel
 */
static inline
emb_2d_color_t emb_2d_draw_rect_pack_rgb565(uint32_t wRed,
                                            uint32_t wGreen,
                                            uint32_t wBlue)
{
    return (emb_2d_color_t)((wRed << 11) | (wGreen << 5) | wBlue);
}
#endif

/**
 * @brief  paint one pixel from its outer and ring coverage
 * @param  ptPixel: pointer to the target pixel
 * @param  chOuter: coverage of the outer shape, not 0
 * @param  chRing:  coverage of the ring (outer minus inner), <= chOuter
 * @param  ptCtx:   colors and opacities of the layer
 * @note   RGB565 blends by opacity; other color depths write the color
 *         wherever the resulting alpha is not zero.
 */
static inline
void emb_2d_draw_rect_pixel(      emb_2d_color_t         *ptPixel,
                                  uint8_t                 chOuter,
                                  uint8_t                 chRing,
                            const emb_2d_draw_rect_ctx_t *ptCtx)
{
    const emb_2d_color_t tFillColor    = ptCtx->tFillColor;
    const emb_2d_color_t tRingColor    = ptCtx->tRingColor;
    const uint8_t        chFillOpacity = ptCtx->chFillOpacity;
    const uint8_t        chRingOpacity = ptCtx->chRingOpacity;

#if EMB_2D_COLOR_FORMAT == 16
    if(255 == chFillOpacity && 255 == chRingOpacity)
    {
        /* wFill + wRing + wTarget == 255, so every numerator is at most
           63 * 255 + 127 = 16192: the shift-add division is exact */
        uint32_t wRing   = chRing;
        uint32_t wFill   = (uint32_t)chOuter - wRing;
        uint32_t wTarget = 255U - chOuter;
        uint32_t wPixel  = wTarget ? (uint32_t)*ptPixel : 0U;

        uint32_t wRed   = emb_2d_div255(ptCtx->wFillRed * wFill + ptCtx->wRingRed * wRing
                                      + (wPixel >> 11) * wTarget + 127U);
        uint32_t wGreen = emb_2d_div255(ptCtx->wFillGreen * wFill + ptCtx->wRingGreen * wRing
                                      + ((wPixel >> 5) & 63U) * wTarget + 127U);
        uint32_t wBlue  = emb_2d_div255(ptCtx->wFillBlue * wFill + ptCtx->wRingBlue * wRing
                                      + (wPixel & 31U) * wTarget + 127U);
        *ptPixel = emb_2d_draw_rect_pack_rgb565(wRed, wGreen, wBlue);
    }
    else if(0 == chRing)
    {
        emb_2d_rgb565_pixel_blend(tFillColor, ptPixel,
                                  emb_2d_alpha_mul(chOuter, chFillOpacity));
    }
    else if(0 == chFillOpacity)
    {
        emb_2d_rgb565_pixel_blend(tRingColor, ptPixel,
                                  emb_2d_alpha_mul(chRing, chRingOpacity));
    }
    else
    {
        /* The ring and the fill share this pixel. Average them with the
           target in a single step: blending twice would leave a seam of
           the fill color along the outer edge. The weights are scaled
           to 255^3, so every RGB565 channel sum still fits in uint32_t. */
        const uint32_t wScale     = EMB_2D_BLEND_SCALE_255_CUBED;
        const uint32_t wHalfScale = wScale / 2U;
        uint32_t wRing   = (uint32_t)chRing * chRingOpacity;
        uint32_t wFill   = ((uint32_t)chOuter * 255U - wRing) * chFillOpacity;
        wRing           *= 255U;
        uint32_t wTarget = wScale - wRing - wFill;
        uint32_t wPixel  = (uint32_t)*ptPixel;

        uint32_t wRed   = (ptCtx->wFillRed   * wFill + ptCtx->wRingRed   * wRing
                         + (wPixel >> 11) * wTarget + wHalfScale) / wScale;
        uint32_t wGreen = (ptCtx->wFillGreen * wFill + ptCtx->wRingGreen * wRing
                         + ((wPixel >> 5) & 63U) * wTarget + wHalfScale) / wScale;
        uint32_t wBlue  = (ptCtx->wFillBlue  * wFill + ptCtx->wRingBlue  * wRing
                         + (wPixel & 31U) * wTarget + wHalfScale) / wScale;
        *ptPixel = emb_2d_draw_rect_pack_rgb565(wRed, wGreen, wBlue);
    }
#else
    if(0 != emb_2d_alpha_mul(chRing, chRingOpacity))
    {
        *ptPixel = tRingColor;
    }
    else if(0 != emb_2d_alpha_mul(chOuter, chFillOpacity))
    {
        *ptPixel = tFillColor;
    }
#endif
}

/**
 * @brief  paint a stretch of pixels that are fully covered by the ring
 * @param  ptPixel: pointer to the first pixel of the stretch
 * @param  hwCount: number of pixels
 * @param  ptCtx:   colors and opacities of the layer
 * @note   Gives the same pixels as emb_2d_draw_rect_pixel() with an outer and
 *         a ring coverage of 255. The weights are constant across the span.
 */
static inline
void emb_2d_draw_rect_ring_span(      emb_2d_color_t         *ptPixel,
                                      uint16_t                hwCount,
                                const emb_2d_draw_rect_ctx_t *ptCtx)
{
#if EMB_2D_COLOR_FORMAT == 16
    if(255 != ptCtx->chRingOpacity && 0 != ptCtx->chFillOpacity)
    {
        const uint32_t wScale  = EMB_2D_RECT_RING_WEIGHT_SCALE;
        uint32_t       wTarget = ptCtx->wSolidRingTarget;

        if(0 == wTarget)
        {
            emb_2d_draw_rect_fill_span(ptPixel, hwCount,
                                       emb_2d_draw_rect_pack_rgb565(ptCtx->wSolidRingRed   / wScale,
                                                                    ptCtx->wSolidRingGreen / wScale,
                                                                    ptCtx->wSolidRingBlue  / wScale),
                                       255);
            return;
        }

        for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
        {
            uint32_t wPixel = (uint32_t)ptPixel[hwIndex];
            uint32_t wRed   = (ptCtx->wSolidRingRed   + (wPixel >> 11) * wTarget) / wScale;
            uint32_t wGreen = (ptCtx->wSolidRingGreen + ((wPixel >> 5) & 63U) * wTarget) / wScale;
            uint32_t wBlue  = (ptCtx->wSolidRingBlue  + (wPixel & 31U) * wTarget) / wScale;
            ptPixel[hwIndex] = emb_2d_draw_rect_pack_rgb565(wRed, wGreen, wBlue);
        }
        return;
    }
#endif

    emb_2d_draw_rect_fill_span(ptPixel, hwCount, ptCtx->tRingColor, ptCtx->chRingOpacity);
}

/** Return the coverage of this span and shorten its end at the next change. */
static inline
emb_2d_draw_rect_coverage_t emb_2d_draw_rect_next_coverage_span(const emb_2d_mask_round_spans_t *ptSpans,
                                                                      emb_2d_value_t             iX,
                                                                      emb_2d_value_t            *piTo)
{
    if(iX < ptSpans->iFrom)
    {
        *piTo = MIN(*piTo, ptSpans->iFrom);
        return EMB_2D_RECT_COVERAGE_NONE;
    }
    if(iX >= ptSpans->iTo)
    {
        return EMB_2D_RECT_COVERAGE_NONE;
    }
    if(iX < ptSpans->iSolidFrom)
    {
        *piTo = MIN(*piTo, ptSpans->iSolidFrom);
        return EMB_2D_RECT_COVERAGE_PARTIAL;
    }
    if(iX < ptSpans->iSolidTo)
    {
        *piTo = MIN(*piTo, ptSpans->iSolidTo);
        return EMB_2D_RECT_COVERAGE_FULL;
    }

    *piTo = MIN(*piTo, ptSpans->iTo);
    return EMB_2D_RECT_COVERAGE_PARTIAL;
}

/** Return the coverage (0..255) of one pixel from its span coverage. */
static inline
uint8_t emb_2d_draw_rect_span_alpha(const emb_2d_mask_round_spans_t *ptSpans,
                                    emb_2d_draw_rect_coverage_t      tCoverage,
                                    emb_2d_value_t                   iX)
{
    switch(tCoverage)
    {
        case EMB_2D_RECT_COVERAGE_FULL:
            return 255;
        case EMB_2D_RECT_COVERAGE_PARTIAL:
            return emb_2d_mask_round_span_get_partial_coverage(ptSpans, iX);
        default:
            return 0;
    }
}

/**
 * @brief  paint the part of ptOuter inside the surface: the ring between ptOuter
 *         and ptInner with the ring color, the area inside ptInner with the
 *         fill color
 * @param  ptSurface:     pointer to the surface
 * @param  ptOuter:       pointer to the outer shape
 * @param  ptInner:       pointer to the inner shape
 * @param  tFillColor:    color of the area inside ptInner
 * @param  chFillOpacity: opacity of the area inside ptInner
 * @param  tRingColor:    color of the ring between ptOuter and ptInner
 * @param  chRingOpacity: opacity of the ring between ptOuter and ptInner
 * @note   Both shapes are anti-aliased by their A8 coverage. RGB565 blends by
 *         opacity; other color depths write the color wherever the resulting
 *         alpha is not zero.
 */
static void emb_2d_draw_rect_layer(      emb_2d_surface_t           *ptSurface,
                                   const emb_2d_mask_rounded_rect_t *ptOuter,
                                   const emb_2d_mask_rounded_rect_t *ptInner,
                                         emb_2d_color_t              tFillColor,
                                         uint8_t                     chFillOpacity,
                                         emb_2d_color_t              tRingColor,
                                         uint8_t                     chRingOpacity)
{
    if(0 == chFillOpacity && 0 == chRingOpacity)
    {
        return;
    }

    /* Clip the expanded layer to the surface. */
    emb_2d_value_t iSurfaceX = ptSurface->tBounds.tLocation.iX;
    emb_2d_value_t iSurfaceY = ptSurface->tBounds.tLocation.iY;
    emb_2d_value_t iLeft     = MAX(ptOuter->iLeft, iSurfaceX);
    emb_2d_value_t iTop      = MAX(ptOuter->iTop, iSurfaceY);
    emb_2d_value_t iRight    = MIN(ptOuter->iRight,
                                   (emb_2d_value_t)(iSurfaceX + ptSurface->tBounds.tSize.iWidth));
    emb_2d_value_t iBottom   = MIN(ptOuter->iBottom,
                                   (emb_2d_value_t)(iSurfaceY + ptSurface->tBounds.tSize.iHeight));
    if(iLeft >= iRight || iTop >= iBottom)
    {
        return;
    }

    emb_2d_draw_rect_ctx_t tCtx;
    emb_2d_draw_rect_ctx_init(&tCtx, tFillColor, chFillOpacity, tRingColor, chRingOpacity);

    bool bRing = (0 != chRingOpacity);

    for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
    {
        emb_2d_mask_round_spans_t tOuter;
        emb_2d_mask_rounded_rect_get_coverage_spans(ptOuter, iY, &tOuter);
        emb_2d_value_t iFrom = MAX(iLeft, tOuter.iFrom);
        emb_2d_value_t iTo   = MIN(iRight, tOuter.iTo);
        if(iFrom >= iTo)
        {
            continue;
        }

        emb_2d_mask_round_spans_t tInner;
        if(bRing)
        {
            emb_2d_mask_rounded_rect_get_coverage_spans(ptInner, iY, &tInner);
        }
        emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY);

        /* Walk from one coverage boundary to the next; only the partial
           edges need per-pixel coverage values. */
        for(emb_2d_value_t iX = iFrom; iX < iTo; )
        {
            emb_2d_value_t iEnd = iTo;
            emb_2d_draw_rect_coverage_t tOuterCoverage
                = emb_2d_draw_rect_next_coverage_span(&tOuter, iX, &iEnd);
            emb_2d_draw_rect_coverage_t tInnerCoverage = EMB_2D_RECT_COVERAGE_FULL;
            if(bRing)
            {
                tInnerCoverage = emb_2d_draw_rect_next_coverage_span(&tInner, iX, &iEnd);
            }

            emb_2d_color_t *ptPixel = &ptRow[iX - iSurfaceX];
            uint16_t hwCount = (uint16_t)(iEnd - iX);
            if(    EMB_2D_RECT_COVERAGE_FULL == tOuterCoverage
                && EMB_2D_RECT_COVERAGE_FULL == tInnerCoverage)
            {
                emb_2d_draw_rect_fill_span(ptPixel, hwCount, tFillColor, chFillOpacity);
            }
            else if(    EMB_2D_RECT_COVERAGE_FULL == tOuterCoverage
                     && EMB_2D_RECT_COVERAGE_NONE == tInnerCoverage)
            {
                emb_2d_draw_rect_ring_span(ptPixel, hwCount, &tCtx);
            }
            else
            {
                for(emb_2d_value_t iPixel = iX; iPixel < iEnd; iPixel++)
                {
                    uint8_t chOuter = (EMB_2D_RECT_COVERAGE_FULL == tOuterCoverage)
                                    ? 255
                                    : emb_2d_mask_round_span_get_partial_coverage(&tOuter, iPixel);
                    uint8_t chRing = 0;
                    if(bRing)
                    {
                        uint8_t chInner = emb_2d_draw_rect_span_alpha(&tInner, tInnerCoverage, iPixel);
                        chRing = (chOuter > chInner) ? (uint8_t)(chOuter - chInner) : 0;
                    }

                    emb_2d_draw_rect_pixel(ptPixel++, chOuter, chRing, &tCtx);
                }
            }
            iX = iEnd;
        }
    }
}

/*============================ END ===========================================*/
