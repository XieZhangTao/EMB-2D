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

#ifndef EMB_2D_MASK_H
#define EMB_2D_MASK_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_region.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct emb_2d_mask_shape_t emb_2d_mask_shape_t;

/**
 * @brief  provider callback: A8 coverage of one pixel
 * @param  ptShape: mask shape owning the callback context
 * @param  iX:      pixel x, always inside tBounds
 * @param  iY:      pixel y, always inside tBounds
 * @return A8 coverage, 0..255
 */
typedef uint8_t (*emb_2d_mask_get_pixel_coverage_t)(const emb_2d_mask_shape_t *ptShape,
                                                    emb_2d_value_t             iX,
                                                    emb_2d_value_t             iY);

/**
 * @brief  optional provider callback: A8 coverage of a horizontal run
 * @param  ptShape:     mask shape owning the callback context
 * @param  iX:          first pixel x, always inside tBounds
 * @param  iY:          row y, always inside tBounds
 * @param  hwCount:     run length, never zero
 * @param  pchCoverage: receives one A8 value per pixel
 * @note   The buffer is not pre-cleared, so the callback must write every byte.
 */
typedef void (*emb_2d_mask_get_row_coverage_t)(const emb_2d_mask_shape_t *ptShape,
                                               emb_2d_value_t             iX,
                                               emb_2d_value_t             iY,
                                               uint16_t                   hwCount,
                                               uint8_t                   *pchCoverage);

/**
 * @brief  optional provider callback: the part of a row that can be non-zero
 * @param  ptShape: pointer to the mask
 * @param  iY:      the row, always inside tBounds
 * @param  piFrom:  receives the first pixel that can be non-zero
 * @param  piTo:    receives the end (exclusive) of the pixels that can be non-zero
 * @return false when the whole row is 0, in which case nothing is written
 * @note   Pixels outside [*piFrom, *piTo) must be 0, inside they may be 0 as
 *         well. The range may exceed tBounds, the caller clips it.
 */
typedef bool (*emb_2d_mask_get_candidate_span_t)(const emb_2d_mask_shape_t *ptShape,
                                                 emb_2d_value_t             iY,
                                                 emb_2d_value_t            *piFrom,
                                                 emb_2d_value_t            *piTo);

struct emb_2d_mask_shape_t {
    emb_2d_region_t                  tBounds;
    void                            *ptContext;
    emb_2d_mask_get_pixel_coverage_t fnGetPixelCoverage; /*!< optional, may be NULL */
    emb_2d_mask_get_row_coverage_t   fnGetRowCoverage;   /*!< optional, may be NULL */
    emb_2d_mask_get_candidate_span_t fnGetCandidateSpan; /*!< optional, may be NULL */
};

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  get the A8 coverage of a generic mask at one pixel
 * @param  ptShape: mask shape, may be NULL
 * @param  iX:      pixel x
 * @param  iY:      pixel y
 * @return 0 for a NULL shape, a shape with no coverage provider, or a pixel
 *         outside tBounds; otherwise the provider's coverage
 */
extern
uint8_t emb_2d_mask_shape_get_pixel_coverage(const emb_2d_mask_shape_t *ptShape,
                                                   emb_2d_value_t       iX,
                                                   emb_2d_value_t       iY);

/**
 * @brief  get the A8 coverage of a horizontal run of a generic mask
 * @param  ptShape:     mask shape, may be NULL
 * @param  iX:          x of the first pixel
 * @param  iY:          y of the run
 * @param  hwCount:     run length, never zero
 * @param  pchCoverage: receives one A8 value per pixel
 * @note   Pixels outside tBounds are written as 0. The exclusive end of
 *         the run and the mask bounds must fit in emb_2d_value_t.
 *         The inside part uses fnGetRowCoverage or fnGetPixelCoverage.
 */
extern
void emb_2d_mask_shape_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                              emb_2d_value_t       iX,
                                              emb_2d_value_t       iY,
                                              uint16_t             hwCount,
                                              uint8_t             *pchCoverage);

/**
 * @brief  fill a run that is known to lie inside a generic mask
 * @param  ptShape:     non-null mask with fnGetRowCoverage or fnGetPixelCoverage
 * @param  iX:          x of the first pixel, inside tBounds
 * @param  iY:          row y, inside tBounds
 * @param  hwCount:     run length, never zero
 * @param  pchCoverage: receives one A8 value per pixel
 */
extern
void emb_2d_mask_shape_get_row_coverage_inside(const emb_2d_mask_shape_t *ptShape,
                                                     emb_2d_value_t       iX,
                                                     emb_2d_value_t       iY,
                                                     uint16_t             hwCount,
                                                     uint8_t             *pchCoverage);

/**
 * @brief  get the part of a row of a generic mask that can be non-zero
 * @param  ptShape: mask shape, may be NULL
 * @param  iY:      row y
 * @param  piFrom:  receives the first candidate column
 * @param  piTo:    receives the candidate end column, exclusive
 * @return false for a NULL shape, a row outside tBounds, or an empty span
 * @note   The returned span is clipped to tBounds.
 */
extern
bool emb_2d_mask_shape_get_candidate_span(const emb_2d_mask_shape_t *ptShape,
                                                emb_2d_value_t       iY,
                                                emb_2d_value_t      *piFrom,
                                                emb_2d_value_t      *piTo);

/**
 * @brief  get a candidate span for a row known to lie inside a generic mask
 * @param  ptShape: non-null mask
 * @param  iY:      row y, inside tBounds
 * @param  piFrom:  receives the first candidate column
 * @param  piTo:    receives the candidate end column, exclusive
 * @return false when the span is empty
 */
extern
bool emb_2d_mask_shape_get_candidate_span_inside(const emb_2d_mask_shape_t *ptShape,
                                                       emb_2d_value_t       iY,
                                                       emb_2d_value_t      *piFrom,
                                                       emb_2d_value_t      *piTo);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  the pixel columns u of a row with |8 * u + iBias| <= iReach
 * @param  iReach: reach in 1/8 px
 * @param  iBias:  offset of the column origin from the centre, in 1/8 px
 * @param  piFrom: receives the first column
 * @param  piTo:   receives the end column, exclusive
 * @note   Shared by the arc (iBias = 4, a pixel centre sits at 8u + 4) and the
 *         line's round caps: both ask which columns a circle of radius iReach
 *         around a point can touch.
 */
static inline
void emb_2d_mask_columns_within_reach(int32_t  iReach,
                                      int32_t  iBias,
                                      int32_t *piFrom,
                                      int32_t *piTo)
{
    *piFrom = -emb_floor_div(iReach + iBias, 8);
    *piTo   =  emb_floor_div(iReach - iBias, 8) + 1;
}

/**
 * @brief  convert a 1/8-pixel ramp distance to A8 coverage
 * @param  iRamp: distance inward from the coverage edge, in 1/8 px
 * @return 0 for iRamp <= 0, 255 for iRamp >= 8, else 32 * iRamp
 * @note   Shared by the arc and line masks, which ramp over one pixel.
 */
static inline
uint8_t emb_2d_mask_ramp_to_coverage(int32_t iRamp)
{
    int32_t iCoverage = MIN(MAX(iRamp, 0), 8) * 32;

    return (uint8_t)MIN(iCoverage, 255);
}

/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MASK_H */
