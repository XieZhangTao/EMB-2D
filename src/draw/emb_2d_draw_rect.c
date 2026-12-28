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
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_color_t tFillColor;
    emb_2d_color_t tRingColor;
    uint8_t        chFillOpacity;
    uint8_t        chRingOpacity;
    emb_2d_color_t tSolidRingColor;
    uint8_t        chSolidRingOpacity;
#if EMB_2D_COLOR_FORMAT == 16
    uint32_t       wFillRB;
    uint32_t       wFillGreen;
    uint32_t       wRingRB;
    uint32_t       wRingGreen;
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
void emb_2d_draw_rect(      emb_2d_surface_t       *ptSurface,
                      const emb_2d_region_t        *ptRegion,
                      const emb_2d_draw_rect_dsc_t *ptDsc)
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
    tBody.iRadius = MIN(ptDsc->chRadius,
                        MIN(ptRegion->tSize.iWidth, ptRegion->tSize.iHeight) / 2);

    /* Shadow: the shadow core first, then bands that fade out around it */
    if(0 != ptDsc->chShadowOpacity)
    {
        /* Draw the shadow core */
        emb_2d_mask_rounded_rect_t tCore;
        emb_2d_draw_rect_expand(&tBody, ptDsc->chShadowWidth, &tCore);
        tCore.iLeft   += ptDsc->iShadowOffsetX;
        tCore.iRight  += ptDsc->iShadowOffsetX;
        tCore.iTop    += ptDsc->iShadowOffsetY;
        tCore.iBottom += ptDsc->iShadowOffsetY;
        emb_2d_draw_rect_layer(ptSurface,
                               &tCore,
                               &s_tEmptyMask,
                               0,
                               0,
                               ptDsc->tShadowColor,
                               ptDsc->chShadowOpacity);

        /* Draw the shadow bands around the core, fading out to zero */
        int32_t iBlur  = ptDsc->chShadowBlur;
        int32_t iBands = MIN(iBlur, ptDsc->chShadowOpacity);
        emb_2d_mask_rounded_rect_t tInner = tCore;
        for(int32_t iBand = 1; iBand <= iBands; iBand++)
        {
            emb_2d_value_t iDistance = (iBand * iBlur + iBands - 1) / iBands;
            uint8_t chOpacity = ptDsc->chShadowOpacity
                              * (iBlur + 1 - iDistance)
                              / (iBlur + 1);

            emb_2d_mask_rounded_rect_t tOuter;
            emb_2d_draw_rect_expand(&tCore, iDistance, &tOuter);
            emb_2d_draw_rect_layer(ptSurface,
                                   &tOuter,
                                   &tInner,
                                   0,
                                   0,
                                   ptDsc->tShadowColor,
                                   chOpacity);
            tInner = tOuter;
        }
    }

    /* Body: the border is the ring between the body and the body shrunk by
       the border width, the fill is whatever is left inside */
    if(0 != ptDsc->chBorderOpacity && ptDsc->chBorderWidth > 0)
    {
        emb_2d_mask_rounded_rect_t tBorderInner;
        emb_2d_draw_rect_expand(&tBody, -ptDsc->chBorderWidth, &tBorderInner);
        emb_2d_draw_rect_layer(ptSurface,
                               &tBody,
                               &tBorderInner,
                               ptDsc->tFillColor,
                               ptDsc->chFillOpacity,
                               ptDsc->tBorderColor,
                               ptDsc->chBorderOpacity);
    }
    else
    {
        emb_2d_draw_rect_layer(ptSurface,
                               &tBody,
                               &s_tEmptyMask,
                               ptDsc->tFillColor,
                               ptDsc->chFillOpacity,
                               0,
                               0);
    }

    /* Outline: the ring outside the body, separated from it by the padding */
    if(0 != ptDsc->chOutlineOpacity && ptDsc->chOutlineWidth > 0)
    {
        emb_2d_mask_rounded_rect_t tOutlineInner;
        emb_2d_mask_rounded_rect_t tOutlineOuter;
        emb_2d_draw_rect_expand(&tBody, ptDsc->chOutlinePadding, &tOutlineInner);
        emb_2d_draw_rect_expand(&tOutlineInner, ptDsc->chOutlineWidth, &tOutlineOuter);
        emb_2d_draw_rect_layer(ptSurface,
                               &tOutlineOuter,
                               &tOutlineInner,
                               0,
                               0,
                               ptDsc->tOutlineColor,
                               ptDsc->chOutlineOpacity);
    }
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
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

/**
 * @brief  Prepare colors and blend weights once per rectangle layer.
 * @param  ptCtx:         context shared by all rows of the layer
 * @param  tFillColor:    base color beneath the ring
 * @param  chFillOpacity: fill opacity, 0..255
 * @param  tRingColor:    color of the area between the outer and inner shapes
 * @param  chRingOpacity: ring opacity, 0..255
 * @note   RGB565 pixels fully covered by the ring share the same fill and
 *         ring weights. At anti-aliased edges, coverage varies per pixel.
 */
static inline
void emb_2d_draw_rect_ctx_init(emb_2d_draw_rect_ctx_t *ptCtx,
                               emb_2d_color_t          tFillColor,
                               uint8_t                 chFillOpacity,
                               emb_2d_color_t          tRingColor,
                               uint8_t                 chRingOpacity)
{
    /* Save the original color and opacity. */
    ptCtx->tFillColor    = tFillColor;
    ptCtx->tRingColor    = tRingColor;
    ptCtx->chFillOpacity = chFillOpacity;
    ptCtx->chRingOpacity = chRingOpacity;

#if EMB_2D_COLOR_FORMAT == 16
    /* Put red and blue in separate halfwords for packed RGB565 blending. */
    ptCtx->wFillRB    = (((uint32_t)tFillColor << 5) | tFillColor) & 0x001F001FU;
    ptCtx->wFillGreen = ((uint32_t)tFillColor >> 5) & 63U;
    ptCtx->wRingRB    = (((uint32_t)tRingColor << 5) | tRingColor) & 0x001F001FU;
    ptCtx->wRingGreen = ((uint32_t)tRingColor >> 5) & 63U;

    /* Preblend the ring and fill into one source color and opacity. */
    uint32_t wRing            = (uint32_t)chRingOpacity * 255U;
    uint32_t wFill            = (255U - chRingOpacity) * chFillOpacity;
    uint32_t wSolidRing       = wFill + wRing;
    ptCtx->tSolidRingColor    = tRingColor;
    ptCtx->chSolidRingOpacity = 0;

    if(0 != wSolidRing)
    {
        uint32_t wRed   = ((ptCtx->wFillRB >> 16) * wFill + (ptCtx->wRingRB >> 16) * wRing
                        + wSolidRing / 2U) / wSolidRing;
        uint32_t wGreen = (ptCtx->wFillGreen * wFill + ptCtx->wRingGreen * wRing
                        + wSolidRing / 2U) / wSolidRing;
        uint32_t wBlue  = ((ptCtx->wFillRB & 31U) * wFill + (ptCtx->wRingRB & 31U) * wRing
                        + wSolidRing / 2U) / wSolidRing;
        ptCtx->tSolidRingColor    = EMB_2D_RGB565_PACK(wRed, wGreen, wBlue);
        ptCtx->chSolidRingOpacity = (uint8_t)((wSolidRing + 127U) / 255U);
    }
#else
    /* Other formats have no blend math yet: a covered ring area takes the
       ring color when there is a ring, the fill color otherwise. */
    ptCtx->tSolidRingColor    = (0 != chRingOpacity) ? tRingColor : tFillColor;
    ptCtx->chSolidRingOpacity = (0 != chRingOpacity) ? chRingOpacity : chFillOpacity;
#endif
}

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
        /* Start with 255 parts ring, then replace the fill and target shares.
           Each final R/B sum fits in its own halfword (31 * 255 + 127). */
        uint32_t wRingRB = ptCtx->wRingRB;
        uint32_t wRB     = wRingRB * 255U + 0x007F007FU;
        uint32_t wGreen  = ptCtx->wRingGreen * 255U + 127U;

        if(chOuter != chRing)
        {
            uint32_t wFill   = (uint32_t)chOuter - chRing;
            wRB    += (ptCtx->wFillRB - wRingRB) * wFill;
            wGreen += (ptCtx->wFillGreen - ptCtx->wRingGreen) * wFill;
        }
        if(255 != chOuter)
        {
            uint32_t wTarget   = 255U - chOuter;
            uint32_t wPixel    = *ptPixel;
            uint32_t wTargetRB = ((wPixel << 5) | wPixel) & 0x001F001FU;
            wRB    += (wTargetRB - wRingRB) * wTarget;
            wGreen += (((wPixel >> 5) & 63U) - ptCtx->wRingGreen) * wTarget;
        }

        *ptPixel = EMB_2D_RGB565_PACK(emb_2d_div255(wRB >> 16),
                                      emb_2d_div255(wGreen),
                                      emb_2d_div255(wRB & 0xFFFFU));
    }
    else if(0 == chRing)
    {
        emb_2d_rgb_blend_pixel(ptPixel, tFillColor, emb_2d_alpha_mul(chOuter, chFillOpacity));
    }
    else if(0 == chFillOpacity)
    {
        emb_2d_rgb_blend_pixel(ptPixel, tRingColor, emb_2d_alpha_mul(chRing, chRingOpacity));
    }
    else
    {
        /* Round the ring and remaining fill weights to A8. Assign the rest
           of the 256 parts to the target and round each color only once.
           The two weight roundings and the change of scale move a channel
           by at most 2 * 63 / 256 before the final rounding. */
        uint32_t wRing = emb_2d_alpha_mul(chRing, chRingOpacity);
        uint32_t wFill = emb_2d_alpha_mul(chOuter - wRing, chFillOpacity);
        uint32_t wPixel = *ptPixel;
        uint32_t wTargetRB = ((wPixel << 5) | wPixel) & 0x001F001FU;
        uint32_t wTargetG  = (wPixel >> 5) & 63U;

        /* Two unsigned 16-bit lanes hold the final R/B sums independently. */
        uint32_t wRB = (wTargetRB << 8) + 0x00800080U
                     + (ptCtx->wFillRB - wTargetRB) * wFill
                     + (ptCtx->wRingRB - wTargetRB) * wRing;
        uint32_t wG  = (wTargetG << 8) + 128U
                     + (ptCtx->wFillGreen - wTargetG) * wFill
                     + (ptCtx->wRingGreen - wTargetG) * wRing;
        *ptPixel = EMB_2D_RGB565_PACK(wRB >> 24, wG >> 8, (wRB >> 8) & 31U);
    }
#endif
}

/**
 * @brief  Determine the coverage type and extent of the span starting at iX.
 * @param  ptSpans: coverage spans of the current row
 * @param  iX:      first pixel of the span
 * @param  piTo:    exclusive end of the span, shortened if the coverage type
 *                  changes before the supplied limit
 * @return Coverage type (NONE, PARTIAL or FULL) shared by all pixels in
 *         [iX, *piTo). Pixel coverage may vary within a PARTIAL span.
 */
static inline emb_2d_draw_rect_coverage_t
emb_2d_draw_rect_resolve_coverage_span(const emb_2d_mask_round_spans_t *ptSpans,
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
                                   iSurfaceX + ptSurface->tBounds.tSize.iWidth);
    emb_2d_value_t iBottom   = MIN(ptOuter->iBottom,
                                   iSurfaceY + ptSurface->tBounds.tSize.iHeight);
    bool bRing = (0 != chRingOpacity);

    /* Nothing to draw if the clipped rectangle has no area. */
    if(iLeft >= iRight || iTop >= iBottom)
    {
        return;
    }

    /* Initialize the drawing context. */
    emb_2d_draw_rect_ctx_t tCtx;
    emb_2d_draw_rect_ctx_init(&tCtx, tFillColor, chFillOpacity, tRingColor, chRingOpacity);

    /* Without rounded corners both shapes are plain rectangles: blend whole
       row segments instead of walking the coverage spans. */
    if(0 == ptOuter->iRadius && (!bRing || 0 == ptInner->iRadius))
    {
        /* Inner rectangle clipped to the outer one; empty when they miss. */
        emb_2d_value_t iFillLeft   = iLeft;
        emb_2d_value_t iFillRight  = iRight;
        emb_2d_value_t iFillTop    = iTop;
        emb_2d_value_t iFillBottom = iBottom;
        if(bRing)
        {
            iFillLeft   = MIN(MAX(ptInner->iLeft, iLeft), iRight);
            iFillRight  = MAX(MIN(ptInner->iRight, iRight), iLeft);
            iFillTop    = MIN(MAX(ptInner->iTop, iTop), iBottom);
            iFillBottom = MAX(MIN(ptInner->iBottom, iBottom), iTop);
            if(iFillLeft >= iFillRight || iFillTop >= iFillBottom)
            {
                iFillTop    = iTop;
                iFillBottom = iTop;
            }
        }

        for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
        {
            emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY)
                                  + (iLeft - iSurfaceX);

            /* Top and Bottom Border */
            if(iY < iFillTop || iY >= iFillBottom)
            {
                emb_2d_rgb_blend(ptRow,
                                 (uint16_t)(iRight - iLeft),
                                 tCtx.tSolidRingColor,
                                 tCtx.chSolidRingOpacity);
                continue;
            }

            /* Left Border */
            if(iFillLeft > iLeft)
            {
                emb_2d_rgb_blend(ptRow,
                                 (uint16_t)(iFillLeft - iLeft),
                                 tCtx.tSolidRingColor,
                                 tCtx.chSolidRingOpacity);
            }

            /* Fill */
            emb_2d_rgb_blend(ptRow + (iFillLeft - iLeft),
                             (uint16_t)(iFillRight - iFillLeft),
                             tFillColor,
                             chFillOpacity);

            /* Right Border */
            if(iFillRight < iRight)
            {
                emb_2d_rgb_blend(ptRow + (iFillRight - iLeft),
                                 (uint16_t)(iRight - iFillRight),
                                 tCtx.tSolidRingColor,
                                 tCtx.chSolidRingOpacity);
            }
        }
        return;
    }

    for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
    {
        /* Coverage along one row of a rounded rectangle
         *
         *    None       Partial       Full        Partial       None
         *      |           |            |            |            |
         *      v           v            v            v            v
         *    . . .        + +       # # # # #       + +         . . .
         *
         *    .  No coverage
         *    +  Partial coverage for anti-aliasing
         *    #  Full coverage
         *
         * Clip the visible span [tOuter.iFrom, tOuter.iTo) to [iLeft, iRight).
         */
        emb_2d_mask_round_spans_t tOuter;
        emb_2d_mask_rounded_rect_get_coverage_spans(ptOuter, iY, &tOuter);
        emb_2d_value_t iFrom = MAX(iLeft, tOuter.iFrom);
        emb_2d_value_t iTo   = MIN(iRight, tOuter.iTo);
        if(iFrom >= iTo)
        {
            continue;
        }

        /* Coverage along one row of a rounded rectangle
         *
         *    None       Partial       Full        Partial       None
         *      |           |            |            |            |
         *      v           v            v            v            v
         *    . . .        + +       # # # # #       + +         . . .
         *
         * A border is represented by two rounded rectangles.
         *
         *    Outer   ....++##################++....
         *    Inner   ..........++######++..........
         *            ------------------------------
         *    Ring    ....++####++......++####++....
         *
         *    Ring coverage = MAX(Outer - Inner, 0)
         *
         *    .  No coverage
         *    +  Partial coverage for anti-aliasing
         *    #  Full coverage
         */
        emb_2d_mask_round_spans_t tInner;
        if(bRing)
        {
            emb_2d_mask_rounded_rect_get_coverage_spans(ptInner, iY, &tInner);
        }

        /* Get a pointer to the current row in the surface. */
        emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY);

        for(emb_2d_value_t iX = iFrom; iX < iTo; )
        {
            emb_2d_value_t iEnd = iTo;

            /* Get the coverage of the outer and inner shapes for this span. */
            emb_2d_draw_rect_coverage_t tOuterCoverage, tInnerCoverage;
            tOuterCoverage = emb_2d_draw_rect_resolve_coverage_span(&tOuter, iX, &iEnd);
            if(bRing)
            {
                tInnerCoverage = emb_2d_draw_rect_resolve_coverage_span(&tInner, iX, &iEnd);
            }
            else
            {
                tInnerCoverage = EMB_2D_RECT_COVERAGE_FULL;
            }

            /* Convert screen X to a row offset to locate the first pixel of the span. */
            emb_2d_color_t *ptPixel = &ptRow[iX - iSurfaceX];
            /* Count pixels in [iX, iEnd), excluding iEnd. */
            uint16_t hwCount = (uint16_t)(iEnd - iX);

            /* Both shapes fully cover the current fill span.
             *
             *    Outer   ####################
             *    Inner   ....############....
             *    Fill        ^^^^^^^^^^^^
             */
            if(    EMB_2D_RECT_COVERAGE_FULL == tOuterCoverage
                && EMB_2D_RECT_COVERAGE_FULL == tInnerCoverage)
            {
                emb_2d_rgb_blend(ptPixel, hwCount, tFillColor, chFillOpacity);
            }
            /* The outer shape fully covers the ring spans. The inner shape misses them.
             *
             *    Outer   ####################
             *    Inner   ....############....
             *    Ring    ^^^^            ^^^^
             */
            else if(    EMB_2D_RECT_COVERAGE_FULL == tOuterCoverage
                     && EMB_2D_RECT_COVERAGE_NONE == tInnerCoverage)
            {
                emb_2d_rgb_blend(ptPixel,
                                 hwCount,
                                 tCtx.tSolidRingColor,
                                 tCtx.chSolidRingOpacity);
            }
            /* At either edge, partial coverage (+) varies from pixel to pixel.
             * Blend each marked pixel individually for anti-aliasing.
             *
             *    Outer   ..++############++..
             *    Inner   ......++####++......
             *    Edges     ^^  ^^    ^^  ^^
             */
            else
            {
                for(emb_2d_value_t iPixel = iX; iPixel < iEnd; iPixel++)
                {
                    uint8_t chOuter, chRing;
                    chOuter = (EMB_2D_RECT_COVERAGE_FULL == tOuterCoverage)
                            ? 255
                            : emb_2d_mask_round_span_get_partial_coverage(&tOuter, iPixel);
                    if(bRing)
                    {
                        uint8_t chInner = 0;
                        if(EMB_2D_RECT_COVERAGE_FULL == tInnerCoverage)
                        {
                            chInner = 255;
                        }
                        else if(EMB_2D_RECT_COVERAGE_PARTIAL == tInnerCoverage)
                        {
                            chInner = emb_2d_mask_round_span_get_partial_coverage(&tInner, iPixel);
                        }
                        chRing = MAX(chOuter - chInner, 0);
                    }
                    else
                    {
                        chRing = 0;
                    }

                    emb_2d_draw_rect_pixel(ptPixel++, chOuter, chRing, &tCtx);
                }
            }
            iX = iEnd;
        }
    }
}

/*============================ END ===========================================*/
