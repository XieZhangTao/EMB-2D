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
#include "./mask/emb_2d_mask_rounded_rect.h"
#if EMB_2D_MASK_MODE == 1
#   include "./mask/emb_2d_mask_rounded_rect_cache.h"
#else
#   include "./utility/emb_math.h"
#endif

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static inline uint8_t emb_2d_mask_rounded_rect_corner_coverage(emb_2d_value_t iRadius,
                                                               emb_2d_value_t iEdgeX,
                                                               emb_2d_value_t iEdgeY);
static inline emb_2d_value_t emb_2d_mask_rounded_rect_edge_distance_x(
                                                             const emb_2d_mask_rounded_rect_t *ptMask,
                                                                   emb_2d_value_t              iX);
static inline emb_2d_value_t emb_2d_mask_rounded_rect_edge_distance_y(
                                                             const emb_2d_mask_rounded_rect_t *ptMask,
                                                                   emb_2d_value_t              iY);
#if EMB_2D_MASK_MODE == 1
static inline const 
emb_2d_mask_round_row_t *emb_2d_mask_rounded_rect_cached_row(emb_2d_value_t iRadius,
                                                             emb_2d_value_t iEdgeY);
#endif

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  get the A8 coverage of a rounded rectangle at one pixel
 * @param  ptMask: non-null rounded rectangle
 * @param  iX:     global x coordinate of the pixel
 * @param  iY:     global y coordinate of the pixel
 * @return 0 outside the bounds, 255 on straight edges, else the corner
 *         coverage
 * @note   iRadius must not exceed half the width and height. In cache mode it
 *         must also be <= EMB_2D_MASK_CACHE_MAX_RADIUS, in analytic mode
 *         <= 32767, so that (2 * iRadius + 1)^2 fits in uint32_t.
 */
uint8_t emb_2d_mask_rounded_rect_get_pixel_coverage(const emb_2d_mask_rounded_rect_t *ptMask,
                                                          emb_2d_value_t              iX,
                                                          emb_2d_value_t              iY)
{
    emb_assert(NULL != ptMask);

    if(    iX <  ptMask->iLeft
        || iX >= ptMask->iRight
        || iY <  ptMask->iTop
        || iY >= ptMask->iBottom)
    {
        return 0;
    }

    emb_2d_value_t iRadius = ptMask->iRadius;
    emb_2d_value_t iEdgeX  = emb_2d_mask_rounded_rect_edge_distance_x(ptMask, iX);
    emb_2d_value_t iEdgeY  = emb_2d_mask_rounded_rect_edge_distance_y(ptMask, iY);

    if(iEdgeX >= iRadius || iEdgeY >= iRadius)
    {
        return 255;
    }
    return emb_2d_mask_rounded_rect_corner_coverage(iRadius, iEdgeX, iEdgeY);
}

/**
 * @brief  get the A8 coverage of a horizontal run of a rounded rectangle
 * @param  ptMask:      non-null rounded rectangle
 * @param  iX:          global x coordinate of the first pixel
 * @param  iY:          global y coordinate of the run
 * @param  hwCount:     number of pixels; the run may extend outside the bounds
 * @param  pchCoverage: receives one coverage value per pixel; every byte is
 *                      written
 * @note   Same values and limits as emb_2d_mask_rounded_rect_get_pixel_coverage(),
 *         but the edge distance is evaluated once per row.
 */
void emb_2d_mask_rounded_rect_get_row_coverage(const emb_2d_mask_rounded_rect_t *ptMask,
                                               emb_2d_value_t                    iX,
                                               emb_2d_value_t                    iY,
                                               uint16_t                          hwCount,
                                               uint8_t                          *pchCoverage)
{
    emb_assert(NULL != ptMask);
    emb_assert(NULL != pchCoverage || 0 == hwCount);

    if(0 == hwCount)
    {
        return;
    }

    /* The part of the run inside the bounds, as [iFrom, iTo) */
    int32_t iRunEnd = (int32_t)iX + hwCount;
    int32_t iFrom   = MAX((int32_t)iX, (int32_t)ptMask->iLeft);
    int32_t iTo     = MIN(iRunEnd, (int32_t)ptMask->iRight);

    if(    iY <  ptMask->iTop
        || iY >= ptMask->iBottom
        || iFrom >= iTo)
    {
        memset(pchCoverage, 0, hwCount);
        return;
    }
    /* Only the ends outside the bounds need clearing: the inside part is
       written completely below. */
    if(iFrom > iX)
    {
        memset(pchCoverage, 0, (size_t)(iFrom - iX));
    }
    if(iTo < iRunEnd)
    {
        memset(&pchCoverage[iTo - iX], 0, (size_t)(iRunEnd - iTo));
    }

    emb_2d_mask_rounded_rect_get_row_coverage_inside(ptMask,
                                                     (emb_2d_value_t)iFrom,
                                                     iY,
                                                     (uint16_t)(iTo - iFrom),
                                                     &pchCoverage[iFrom - iX]);
}

/**
 * @brief  get coverage for a run known to be inside a rounded rectangle
 * @param  ptMask:  non-null rounded rectangle
 * @param  iFrom:   first column of a non-empty in-bounds run
 * @param  iY:      row inside the rounded rectangle
 * @param  hwCount: number of pixels in the run
 * @param  pchOut:  receives one coverage value per pixel
 */
void emb_2d_mask_rounded_rect_get_row_coverage_inside(const emb_2d_mask_rounded_rect_t *ptMask,
                                                      emb_2d_value_t                    iFrom,
                                                      emb_2d_value_t                    iY,
                                                      uint16_t                          hwCount,
                                                      uint8_t                          *pchOut)
{
    emb_2d_value_t iTo     = (emb_2d_value_t)(iFrom + hwCount);
    emb_2d_value_t iRadius = ptMask->iRadius;
    emb_2d_value_t iEdgeY  = emb_2d_mask_rounded_rect_edge_distance_y(ptMask, iY);

    /* A row at least iRadius away from the top and bottom is fully straight. */
    if(iEdgeY >= iRadius)
    {
        memset(pchOut, 255, hwCount);
        return;
    }

    /* Corner row: [iLeft, iSolidFrom) and [iSolidTo, iRight) are corner zones,
       the part between them is solid. The zones overlap when the radius is too
       big for the width; then every pixel goes the slow way. */
    emb_2d_value_t iSolidFrom = (emb_2d_value_t)(ptMask->iLeft  + iRadius);
    emb_2d_value_t iSolidTo   = (emb_2d_value_t)(ptMask->iRight - iRadius);

    if(iSolidFrom > iSolidTo)
    {
        for(emb_2d_value_t iPixel = iFrom; iPixel < iTo; iPixel++)
        {
            emb_2d_value_t iEdgeX = emb_2d_mask_rounded_rect_edge_distance_x(ptMask, iPixel);

            *pchOut++ = emb_2d_mask_rounded_rect_corner_coverage(iRadius, iEdgeX, iEdgeY);
        }
        return;
    }

    /* Left corner zone: the distance to the left edge grows with x. */
    emb_2d_value_t iPixel  = iFrom;
    emb_2d_value_t iLeftEnd = (emb_2d_value_t)MIN(iTo, iSolidFrom);
    for(; iPixel < iLeftEnd; iPixel++)
    {
        *pchOut++ = emb_2d_mask_rounded_rect_corner_coverage(iRadius,
                                                             (emb_2d_value_t)(iPixel - ptMask->iLeft),
                                                             iEdgeY);
    }

    /* Straight middle: fully covered. */
    emb_2d_value_t iSolidEnd = (emb_2d_value_t)MIN(iTo, iSolidTo);
    if(iPixel < iSolidEnd)
    {
        int32_t iCount = iSolidEnd - iPixel;

        memset(pchOut, 255, (size_t)iCount);
        pchOut += iCount;
        iPixel  = iSolidEnd;
    }

    /* Right corner zone: the distance to the right edge shrinks with x. */
    for(; iPixel < iTo; iPixel++)
    {
        *pchOut++ = emb_2d_mask_rounded_rect_corner_coverage(iRadius,
                                                             (emb_2d_value_t)(ptMask->iRight - 1 - iPixel),
                                                             iEdgeY);
    }
}

/**
 * @brief  get the stretch of a row that is certainly fully covered
 * @param  ptMask: non-null rounded rectangle
 * @param  iY:     global y coordinate of the row
 * @param  piFrom: receives the first pixel of the stretch
 * @param  piTo:   receives the stretch end, exclusive
 * @return true when a non-empty fully covered stretch exists, otherwise false
 * @note   Every pixel in [*piFrom, *piTo) has coverage 255. The span is the
 *         straight part of the row only: pixels outside it may also be 255
 *         within a corner zone.
 */
bool emb_2d_mask_rounded_rect_get_solid_span(const emb_2d_mask_rounded_rect_t *ptMask,
                                                   emb_2d_value_t              iY,
                                                   emb_2d_value_t             *piFrom,
                                                   emb_2d_value_t             *piTo)
{
    emb_assert(NULL != ptMask && NULL != piFrom && NULL != piTo);

    if(    iY <  ptMask->iTop
        || iY >= ptMask->iBottom)
    {
        return false;
    }

    return emb_2d_mask_rounded_rect_get_solid_span_inside(ptMask, iY, piFrom, piTo);
}

/**
 * @brief  get a fully covered stretch for a row known to be inside
 * @param  ptMask: non-null rounded rectangle
 * @param  iY:     row inside the rounded rectangle
 * @param  piFrom: receives the first pixel of the stretch
 * @param  piTo:   receives the stretch end, exclusive
 * @return true when a non-empty fully covered stretch exists, otherwise false
 */
bool emb_2d_mask_rounded_rect_get_solid_span_inside(const emb_2d_mask_rounded_rect_t *ptMask,
                                                          emb_2d_value_t              iY,
                                                          emb_2d_value_t             *piFrom,
                                                          emb_2d_value_t             *piTo)
{
    emb_2d_value_t iFrom = ptMask->iLeft;
    emb_2d_value_t iTo   = ptMask->iRight;

    /* Corner rows lose iRadius pixels at each end. Rows further from the top
       and bottom than that are solid all the way. */
    if(emb_2d_mask_rounded_rect_edge_distance_y(ptMask, iY) < ptMask->iRadius)
    {
        iFrom += ptMask->iRadius;
        iTo   -= ptMask->iRadius;
    }
    if(iFrom >= iTo)
    {
        return false;
    }
    *piFrom = iFrom;
    *piTo   = iTo;
    return true;
}

/**
 * @brief  get exact visible and solid intervals for one row
 * @param  ptMask:  non-null rounded rectangle
 * @param  iY:      global y coordinate of the row
 * @param  ptSpans: receives the intervals
 * @note   A row outside the shape or an empty shape gives empty intervals. The
 *         radius limits are those of emb_2d_mask_rounded_rect_get_pixel_coverage().
 */
void emb_2d_mask_rounded_rect_get_coverage_spans(const emb_2d_mask_rounded_rect_t *ptMask,
                                                       emb_2d_value_t              iY,
                                                       emb_2d_mask_round_spans_t  *ptSpans)
{
    if(    iY < ptMask->iTop
        || iY >= ptMask->iBottom
        || ptMask->iLeft >= ptMask->iRight)
    {
        *ptSpans = (emb_2d_mask_round_spans_t){0};
        return;
    }

    emb_2d_value_t iRadius = ptMask->iRadius;
    emb_2d_value_t iEdgeY  = emb_2d_mask_rounded_rect_edge_distance_y(ptMask, iY);
    emb_2d_value_t iFirstX = 0;
    emb_2d_value_t iSolidX = 0;

    if(iEdgeY < iRadius)
    {
#if EMB_2D_MASK_MODE == 1
        const emb_2d_mask_round_row_t *ptRow = emb_2d_mask_rounded_rect_cached_row(iRadius, iEdgeY);

        iFirstX = ptRow->iFirstX;
        iSolidX = (emb_2d_value_t)(iFirstX + ptRow->iLength);
        ptSpans->pchPartial = &emb_2d_mask_default_round_cache.pchValues[ptRow->wValueOffset];
#else
        /* First column that rounds to at least 1, and first that rounds to
           255, using the same thresholds as the A8 calculation. */
        uint32_t wDiameter    = (uint32_t)(2 * iRadius + 1);
        uint32_t wDY          = (uint32_t)(2 * (iRadius - iEdgeY) - 1);
        uint32_t wCircle      = wDiameter * wDiameter - wDY * wDY;
        uint32_t wDenominator = 8U * (uint32_t)iRadius;
        uint32_t wVisible     = (wDenominator / 2U + 254U) / 255U;
        uint32_t wSolid       = wDenominator - (wDenominator / 2U) / 255U;
        uint32_t wVisibleRoot = (wCircle > wVisible)
                              ? emb_sqrt(wCircle - wVisible) : 0;
        uint32_t wSolidRoot   = (wCircle > wSolid)
                              ? emb_sqrt(wCircle - wSolid) : 0;

        iFirstX = (emb_2d_value_t)MAX(0, (int32_t)iRadius - (int32_t)((wVisibleRoot + 1U) / 2U));
        iSolidX = (emb_2d_value_t)MAX(0, (int32_t)iRadius - (int32_t)((wSolidRoot + 1U) / 2U));
        ptSpans->wCircle      = wCircle;
        ptSpans->wDenominator = wDenominator;
        ptSpans->iReach       = (emb_2d_value_t)(iRadius - iFirstX);
#endif
    }

    ptSpans->iFrom      = (emb_2d_value_t)(ptMask->iLeft  + iFirstX);
    ptSpans->iTo        = (emb_2d_value_t)(ptMask->iRight - iFirstX);
    ptSpans->iSolidFrom = (emb_2d_value_t)(ptMask->iLeft  + iSolidX);
    ptSpans->iSolidTo   = (emb_2d_value_t)(ptMask->iRight - iSolidX);
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  A8 coverage of a pixel inside a rounded corner
 * @param  iRadius: corner radius in pixels
 * @param  iEdgeX:  distance to the nearest vertical edge, less than iRadius
 * @param  iEdgeY:  distance to the nearest horizontal edge, less than iRadius
 */
static inline
uint8_t emb_2d_mask_rounded_rect_corner_coverage(emb_2d_value_t iRadius,
                                                 emb_2d_value_t iEdgeX,
                                                 emb_2d_value_t iEdgeY)
{
#if EMB_2D_MASK_MODE == 1
    const emb_2d_mask_round_row_t *ptRow = emb_2d_mask_rounded_rect_cached_row(iRadius, iEdgeY);

    if(iEdgeX < ptRow->iFirstX)
    {
        return 0;
    }
    if(iEdgeX >= ptRow->iFirstX + ptRow->iLength)
    {
        return 255;
    }
    return emb_2d_mask_default_round_cache.pchValues[ptRow->wValueOffset + (iEdgeX - ptRow->iFirstX)];
#else
    /* Pixel-centre offset from the corner-circle centre in half pixels. The
       coverage ramps linearly over one pixel across the circle edge:
       alpha = ((2r + 1)^2 - dx^2 - dy^2) / (8r) */
    uint32_t wDX     = (uint32_t)(2 * (iRadius - iEdgeX) - 1);
    uint32_t wDY     = (uint32_t)(2 * (iRadius - iEdgeY) - 1);
    uint32_t wDX2    = wDX * wDX;
    uint32_t wDY2    = wDY * wDY;
    uint32_t wCircle = (uint32_t)(2 * iRadius + 1) * (uint32_t)(2 * iRadius + 1);

    /* wDX2 < wCircle always holds, so the subtraction cannot wrap */
    if(wDY2 >= wCircle - wDX2)
    {
        return 0;
    }

    uint32_t wDiff        = wCircle - wDX2 - wDY2;
    uint32_t wDenominator = 8U * (uint32_t)iRadius;
    if(wDiff >= wDenominator)
    {
        return 255;
    }
    return (uint8_t)((wDiff * 255U + wDenominator / 2U) / wDenominator);
#endif
}

/**
 * @brief  distance from a pixel to the nearest vertical edge of the rectangle
 * @param  ptMask: non-null rounded rectangle
 * @param  iX:     global x of a pixel inside the bounds
 */
static inline
emb_2d_value_t emb_2d_mask_rounded_rect_edge_distance_x(
                                                 const emb_2d_mask_rounded_rect_t *ptMask,
                                                       emb_2d_value_t              iX)
{
    return (emb_2d_value_t)MIN(iX - ptMask->iLeft, ptMask->iRight - 1 - iX);
}

/**
 * @brief  distance from a pixel to the nearest horizontal edge of the rectangle
 * @param  ptMask: non-null rounded rectangle
 * @param  iY:     global y of a pixel inside the bounds
 */
static inline
emb_2d_value_t emb_2d_mask_rounded_rect_edge_distance_y(
                                                 const emb_2d_mask_rounded_rect_t *ptMask,
                                                       emb_2d_value_t              iY)
{
    return (emb_2d_value_t)MIN(iY - ptMask->iTop, ptMask->iBottom - 1 - iY);
}

#if EMB_2D_MASK_MODE == 1
/**
 * @brief  row of the cached quarter-corner table for iRadius, iEdgeY pixels
 *         from the edge
 * @param  iRadius: corner radius in pixels, at most EMB_2D_MASK_CACHE_MAX_RADIUS
 * @param  iEdgeY:  distance to the nearest horizontal edge, less than iRadius
 */
static inline const 
emb_2d_mask_round_row_t *emb_2d_mask_rounded_rect_cached_row(emb_2d_value_t iRadius,
                                                             emb_2d_value_t iEdgeY)
{
    const emb_2d_mask_round_cache_t *ptCache = &emb_2d_mask_default_round_cache;

    emb_assert(iRadius <= EMB_2D_MASK_CACHE_MAX_RADIUS);
    return &ptCache->ptRows[ptCache->pwRadiusOffsets[iRadius] + iEdgeY];
}
#endif
/*============================ END ===========================================*/
