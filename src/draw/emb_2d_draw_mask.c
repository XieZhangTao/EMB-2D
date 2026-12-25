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
#include "./draw/emb_2d_draw_mask.h"
#include "./core/emb_2d_blend.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  paint one color through a generic A8 mask into one surface
 * @param  ptSurface: pointer to the surface
 * @param  ptMask:    pointer to the mask; its tBounds are in global coordinates
 * @param  tColor:    color painted where the mask covers
 * @param  chOpacity: overall opacity, multiplied with the mask coverage
 * @note   Only mask pixels inside the surface are queried.
 *         RGB565 blends by coverage * opacity;
 *         other color depths write the color wherever that product is not
 *         zero. No heap allocation is used.
 */
void emb_2d_draw_mask(      emb_2d_surface_t          *ptSurface,
                      const emb_2d_mask_shape_t       *ptMask,
                            emb_2d_color_t             tColor,
                            uint8_t                    chOpacity)
{
    emb_assert(NULL != ptSurface && NULL != ptMask);
    emb_assert(NULL != ptSurface->ptBuffer);

    if(0 == chOpacity)
    {
        return;
    }

    /* The part of the mask inside the surface */
    emb_2d_region_t tClip;
    if(!emb_2d_region_intersect(&ptMask->tBounds, &ptSurface->tBounds, &tClip))
    {
        return;
    }

    emb_2d_value_t iSurfaceX = ptSurface->tBounds.tLocation.iX;
    emb_2d_value_t iLeft     = tClip.tLocation.iX;
    emb_2d_value_t iTop      = tClip.tLocation.iY;
    emb_2d_value_t iRight    = iLeft + tClip.tSize.iWidth;
    emb_2d_value_t iBottom   = iTop + tClip.tSize.iHeight;

    uint8_t chCoverage[EMB_2D_DRAW_CHUNK];
#if EMB_2D_COLOR_FORMAT == 16
    bool bFullOpacity = (255U == chOpacity);
#endif

    for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
    {
        emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY);

        /* Only the part of the row that can be non-zero is worth asking for */
        emb_2d_value_t iSpanFrom;
        emb_2d_value_t iSpanTo;

        if(!emb_2d_mask_shape_get_candidate_span_inside(ptMask, iY, &iSpanFrom, &iSpanTo))
        {
            continue;
        }
        iSpanFrom = MAX(iSpanFrom, iLeft);
        iSpanTo   = MIN(iSpanTo, iRight);

        for(emb_2d_value_t iX = iSpanFrom; iX < iSpanTo; iX += EMB_2D_DRAW_CHUNK)
        {
            uint16_t hwCount = (uint16_t)MIN(iSpanTo - iX, EMB_2D_DRAW_CHUNK);

            emb_2d_mask_shape_get_row_coverage_inside(ptMask,
                                                      iX,
                                                      iY,
                                                      hwCount,
                                                      chCoverage);

            for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
            {
                emb_2d_color_t *ptPixel = &ptRow[iX - iSurfaceX + hwIndex];
#if EMB_2D_COLOR_FORMAT == 16
                /* at full opacity the coverage is already the alpha: no mul */
                uint8_t chAlpha = bFullOpacity
                                ? chCoverage[hwIndex]
                                : emb_2d_alpha_mul(chCoverage[hwIndex], chOpacity);
#else
                /* Preserve the unmasked copy within the candidate span. */
                uint8_t chAlpha = chOpacity;
#endif
                emb_2d_rgb_blend_pixel(ptPixel, tColor, chAlpha);
            }
        }
    }
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
