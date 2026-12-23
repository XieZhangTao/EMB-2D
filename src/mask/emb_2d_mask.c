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
#include "./mask/emb_2d_mask.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static inline bool emb_2d_mask_shape_has_coverage_provider(const emb_2d_mask_shape_t *ptShape);
static inline bool emb_2d_mask_shape_contains_row(const emb_2d_mask_shape_t *ptShape,
                                                        int32_t              iY);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  get the A8 coverage of a generic mask at one pixel
 * @param  ptShape: mask shape, may be NULL
 * @param  iX:      pixel x
 * @param  iY:      pixel y
 * @return 0 for a NULL shape, a shape with no coverage provider, or a pixel
 *         outside tBounds; otherwise the provider's coverage
 */
uint8_t emb_2d_mask_shape_get_pixel_coverage(const emb_2d_mask_shape_t *ptShape,
                                                   emb_2d_value_t       iX,
                                                   emb_2d_value_t       iY)
{
    if(!emb_2d_mask_shape_has_coverage_provider(ptShape))
    {
        return 0;
    }

    int32_t iLeft = ptShape->tBounds.tLocation.iX;
    int32_t iTop  = ptShape->tBounds.tLocation.iY;
    if(    iX <  iLeft
        || iY <  iTop
        || iX >= iLeft + ptShape->tBounds.tSize.iWidth
        || iY >= iTop  + ptShape->tBounds.tSize.iHeight)
    {
        return 0;
    }

    if(NULL != ptShape->fnGetPixelCoverage)
    {
        return ptShape->fnGetPixelCoverage(ptShape, iX, iY);
    }

    /* Only fnGetRowCoverage is set: the pixel is its one-pixel run. */
    uint8_t chCoverage;
    ptShape->fnGetRowCoverage(ptShape, iX, iY, 1, &chCoverage);
    return chCoverage;
}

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
void emb_2d_mask_shape_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                              emb_2d_value_t       iX,
                                              emb_2d_value_t       iY,
                                              uint16_t             hwCount,
                                              uint8_t             *pchCoverage)
{
    emb_assert(NULL != pchCoverage && 0 != hwCount);

    if(    !emb_2d_mask_shape_has_coverage_provider(ptShape)
        || !emb_2d_mask_shape_contains_row(ptShape, iY))
    {
        memset(pchCoverage, 0, hwCount);
        return;
    }

    int32_t iRunEnd = (int32_t)iX + hwCount;
    int32_t iLeft   = ptShape->tBounds.tLocation.iX;
    int32_t iRight  = iLeft + ptShape->tBounds.tSize.iWidth;
    int32_t iFrom   = MAX((int32_t)iX, iLeft);
    int32_t iTo     = MIN(iRunEnd, iRight);
    if(iFrom >= iTo)
    {
        memset(pchCoverage, 0, hwCount);
        return;
    }

    /* Only the head and tail outside [iFrom, iTo) need clearing, because the
       provider overwrites every byte of the run it is given. */
    if(iFrom > iX)
    {
        memset(pchCoverage, 0, (size_t)(iFrom - iX));
    }
    if(iTo < iRunEnd)
    {
        memset(&pchCoverage[iTo - iX], 0, (size_t)(iRunEnd - iTo));
    }

    emb_2d_mask_shape_get_row_coverage_inside(ptShape,
                                              (emb_2d_value_t)iFrom,
                                              iY,
                                              (uint16_t)(iTo - iFrom),
                                              &pchCoverage[iFrom - iX]);
}

/**
 * @brief  fill a run that is known to lie inside a generic mask
 * @param  ptShape:     non-null mask with fnGetRowCoverage or fnGetPixelCoverage
 * @param  iX:          x of the first pixel, inside tBounds
 * @param  iY:          row y, inside tBounds
 * @param  hwCount:     run length, never zero
 * @param  pchCoverage: receives one A8 value per pixel
 */
void emb_2d_mask_shape_get_row_coverage_inside(const emb_2d_mask_shape_t *ptShape,
                                                     emb_2d_value_t       iX,
                                                     emb_2d_value_t       iY,
                                                     uint16_t             hwCount,
                                                     uint8_t             *pchCoverage)
{
    if(NULL != ptShape->fnGetRowCoverage)
    {
        ptShape->fnGetRowCoverage(ptShape, iX, iY, hwCount, pchCoverage);
        return;
    }

    emb_2d_mask_get_pixel_coverage_t fnGetPixelCoverage = ptShape->fnGetPixelCoverage;
    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++, iX++)
    {
        pchCoverage[hwIndex] = fnGetPixelCoverage(ptShape, iX, iY);
    }
}

/**
 * @brief  get the part of a row of a generic mask that can be non-zero
 * @param  ptShape: mask shape, may be NULL
 * @param  iY:      row y
 * @param  piFrom:  receives the first candidate column
 * @param  piTo:    receives the candidate end column, exclusive
 * @return false for a NULL shape, a row outside tBounds, or an empty span
 * @note   The returned span is clipped to tBounds.
 */
bool emb_2d_mask_shape_get_candidate_span(const emb_2d_mask_shape_t *ptShape,
                                                emb_2d_value_t       iY,
                                                emb_2d_value_t      *piFrom,
                                                emb_2d_value_t      *piTo)
{
    emb_assert(NULL != piFrom && NULL != piTo);

    if(NULL == ptShape || !emb_2d_mask_shape_contains_row(ptShape, iY))
    {
        return false;
    }

    return emb_2d_mask_shape_get_candidate_span_inside(ptShape, iY, piFrom, piTo);
}

/**
 * @brief  get a candidate span for a row known to lie inside a generic mask
 * @param  ptShape: non-null mask
 * @param  iY:      row y, inside tBounds
 * @param  piFrom:  receives the first candidate column
 * @param  piTo:    receives the candidate end column, exclusive
 * @return false when the span is empty
 */
bool emb_2d_mask_shape_get_candidate_span_inside(const emb_2d_mask_shape_t *ptShape,
                                                       emb_2d_value_t       iY,
                                                       emb_2d_value_t      *piFrom,
                                                       emb_2d_value_t      *piTo)
{
    int32_t iFrom = ptShape->tBounds.tLocation.iX;
    int32_t iTo   = iFrom + ptShape->tBounds.tSize.iWidth;

    if(NULL != ptShape->fnGetCandidateSpan)
    {
        emb_2d_value_t iSpanFrom;
        emb_2d_value_t iSpanTo;

        if(!ptShape->fnGetCandidateSpan(ptShape, iY, &iSpanFrom, &iSpanTo))
        {
            return false;
        }
        iFrom = MAX(iFrom, (int32_t)iSpanFrom);
        iTo   = MIN(iTo, (int32_t)iSpanTo);
    }
    if(iFrom >= iTo)
    {
        return false;
    }
    *piFrom = (emb_2d_value_t)iFrom;
    *piTo   = (emb_2d_value_t)iTo;
    return true;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  test whether a shape can report coverage at all
 * @param  ptShape: mask shape, may be NULL
 * @return true when the shape is non-null and has a pixel or row callback
 */
static inline
bool emb_2d_mask_shape_has_coverage_provider(const emb_2d_mask_shape_t *ptShape)
{
    return    NULL != ptShape
           && (NULL != ptShape->fnGetPixelCoverage || NULL != ptShape->fnGetRowCoverage);
}

/**
 * @brief  test whether a row lies inside the shape's tBounds
 * @param  ptShape: non-null mask shape
 * @param  iY:      row y
 * @return true when iTop <= iY < iTop + height
 */
static inline
bool emb_2d_mask_shape_contains_row(const emb_2d_mask_shape_t *ptShape,
                                          int32_t              iY)
{
    int32_t iTop = ptShape->tBounds.tLocation.iY;

    return iY >= iTop && iY < iTop + ptShape->tBounds.tSize.iHeight;
}

/*============================ END ===========================================*/
