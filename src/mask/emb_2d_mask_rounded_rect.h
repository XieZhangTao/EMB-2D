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

#ifndef EMB_2D_MASK_ROUNDED_RECT_H
#define EMB_2D_MASK_ROUNDED_RECT_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_type.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_value_t iLeft;
    emb_2d_value_t iTop;
    emb_2d_value_t iRight;
    emb_2d_value_t iBottom;
    emb_2d_value_t iRadius;
} emb_2d_mask_rounded_rect_t;

typedef struct {
    emb_2d_value_t iFrom;      /*!< first visible column                       */
    emb_2d_value_t iTo;        /*!< visible end, exclusive                     */
    emb_2d_value_t iSolidFrom; /*!< first fully covered column                 */
    emb_2d_value_t iSolidTo;   /*!< solid end, exclusive                       */
#if EMB_2D_MASK_MODE == 1
    const uint8_t *pchPartial; /*!< packed values of the corner zones          */
#else
    uint32_t wCircle;          /*!< corner circle slack left on this row       */
    uint32_t wDenominator;     /*!< 8 * iRadius, the ramp denominator          */
    emb_2d_value_t iReach;     /*!< columns from the edge to the circle centre */
#endif
} emb_2d_mask_round_spans_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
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
extern
uint8_t emb_2d_mask_rounded_rect_get_pixel_coverage(const emb_2d_mask_rounded_rect_t *ptMask,
                                                          emb_2d_value_t              iX,
                                                          emb_2d_value_t              iY);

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
extern
void emb_2d_mask_rounded_rect_get_row_coverage(const emb_2d_mask_rounded_rect_t *ptMask,
                                                     emb_2d_value_t              iX,
                                                     emb_2d_value_t              iY,
                                                     uint16_t                    hwCount,
                                                     uint8_t                    *pchCoverage);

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
extern
bool emb_2d_mask_rounded_rect_get_solid_span(const emb_2d_mask_rounded_rect_t *ptMask,
                                                   emb_2d_value_t              iY,
                                                   emb_2d_value_t             *piFrom,
                                                   emb_2d_value_t             *piTo);

/**
 * @brief  get coverage for a run known to be inside a rounded rectangle
 * @param  ptMask:  non-null rounded rectangle
 * @param  iFrom:   first column of a non-empty in-bounds run
 * @param  iY:      row inside the rounded rectangle
 * @param  hwCount: number of pixels in the run
 * @param  pchOut:  receives one coverage value per pixel
 */
extern
void emb_2d_mask_rounded_rect_get_row_coverage_inside(const emb_2d_mask_rounded_rect_t *ptMask,
                                                            emb_2d_value_t              iFrom,
                                                            emb_2d_value_t              iY,
                                                            uint16_t                    hwCount,
                                                            uint8_t                    *pchOut);

/**
 * @brief  get a fully covered stretch for a row known to be inside
 * @param  ptMask: non-null rounded rectangle
 * @param  iY:     row inside the rounded rectangle
 * @param  piFrom: receives the first pixel of the stretch
 * @param  piTo:   receives the stretch end, exclusive
 * @return true when a non-empty fully covered stretch exists, otherwise false
 */
extern
bool emb_2d_mask_rounded_rect_get_solid_span_inside(const emb_2d_mask_rounded_rect_t *ptMask,
                                                          emb_2d_value_t              iY,
                                                          emb_2d_value_t             *piFrom,
                                                          emb_2d_value_t             *piTo);

/**
 * @brief  get exact visible and solid intervals for one row
 * @param  ptMask:  non-null rounded rectangle
 * @param  iY:      global y coordinate of the row
 * @param  ptSpans: receives the intervals
 * @note   A row outside the shape or an empty shape gives empty intervals. The
 *         radius limits are those of emb_2d_mask_rounded_rect_get_pixel_coverage().
 */
extern
void emb_2d_mask_rounded_rect_get_coverage_spans(const emb_2d_mask_rounded_rect_t *ptMask,
                                                       emb_2d_value_t              iY,
                                                       emb_2d_mask_round_spans_t  *ptSpans);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  get the coverage of a column in either partial interval of a row
 * @note   rounded_rect names operations on the shape. The shorter round_span
 *         prefix names operations on one row of precomputed rounded rectangle
 *         spans (emb_2d_mask_round_spans_t).
 * @note   The column must be visible and outside the solid interval.
 */
static inline
uint8_t emb_2d_mask_round_span_get_partial_coverage(const emb_2d_mask_round_spans_t *ptSpans,
                                                          emb_2d_value_t             iX)
{
    emb_2d_value_t iOffset = (emb_2d_value_t)MIN(iX - ptSpans->iFrom, ptSpans->iTo - 1 - iX);
#if EMB_2D_MASK_MODE == 1
    return ptSpans->pchPartial[iOffset];
#else
    /* Same linear ramp as the corner: (circle - dx^2) / (8 * radius). */
    uint32_t wDX   = (uint32_t)(2 * (ptSpans->iReach - iOffset) - 1);
    uint32_t wDiff = ptSpans->wCircle - wDX * wDX;
    return (uint8_t)((wDiff * 255U + ptSpans->wDenominator / 2U) / ptSpans->wDenominator);
#endif
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MASK_ROUNDED_RECT_H */
