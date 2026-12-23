/****************************************************************************
*  Copyright 2025 xzt (Email:genuine2001@163.com)                           *
*                                                                           *
*  Licensed under the Apache License, Version 2.0 (the "License");          *
*  you may not use this file except in compliance with the License.         *
*  You may obtain a copy of the License at                                  *
*                                                                           *
*     http://www.apache.org/licenses/LICENSE-2.0                            *
*                                                                           *
*
*  Unless required by applicable law or agreed to in writing, software      *
*  distributed under the License is distributed on an "AS IS" BASIS,        *
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. *
*  See the License for the specific language governing permissions and      *
*  limitations under the License.                                           *
*                                                                           *
****************************************************************************/

#ifndef EMB_2D_SURFACE_H
#define EMB_2D_SURFACE_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_color.h"
#include "./core/emb_2d_region.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/**
 * @brief  a block of pixels the drawing functions can paint into
 * @note   This is the only thing the draw layer knows about its destination.
 *         Where the pixels live and why they are there (a partial frame buffer
 *         strip, a canvas in a test, a sprite) is not its concern: the caller
 *         builds a surface and the draw functions clip their shapes to it.
 */
typedef struct {
    emb_2d_color_t *ptBuffer;   /*!< first pixel; row 0 starts here */
    emb_2d_region_t tBounds;    /*!< the screen area these pixels cover */
    uint16_t        hwStride;   /*!< pixels per row, not bytes; 0 means tBounds.tSize.iWidth */
} emb_2d_surface_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  number of pixels from the start of one row to the start of the next
 * @param  ptSurface: pointer to the surface
 * @return the row stride in pixels
 */
static inline
uint16_t emb_2d_surface_get_stride(const emb_2d_surface_t *ptSurface)
{
    return (0 == ptSurface->hwStride)
         ? (uint16_t)ptSurface->tBounds.tSize.iWidth
         : ptSurface->hwStride;
}

/**
 * @brief  pointer to the first pixel of one screen row of the surface
 * @param  ptSurface: pointer to the surface
 * @param  iY:        the row in global screen coordinates
 * @return pointer to the pixel at (tRegion.tLocation.iX, iY)
 * @note   The caller must clip drawing to the surface bounds before accessing the row.
 */
static inline
emb_2d_color_t *emb_2d_surface_get_row_ptr(const emb_2d_surface_t *ptSurface,
                                                 int32_t           iY)
{
    return ptSurface->ptBuffer
         + (iY - ptSurface->tBounds.tLocation.iY)
         * emb_2d_surface_get_stride(ptSurface);
}

/**
 * @brief  create a pixel view clipped to a region in screen coordinates
 * @return false when there are no pixels to draw
 * @note   A clipped view can only draw within its clip. Its caller has already
 *         accounted for that area in the widget's paint bounds.
 */
static inline
bool emb_2d_surface_clip(const emb_2d_surface_t *ptSurface,
                         const emb_2d_region_t  *ptRegion,
                               emb_2d_surface_t *ptView)
{
    emb_2d_region_t tClip;
    if(    NULL == ptSurface->ptBuffer
        || !emb_2d_region_intersect(&ptSurface->tBounds, ptRegion, &tClip))
    {
        return false;
    }
    ptView->ptBuffer = emb_2d_surface_get_row_ptr(ptSurface, tClip.tLocation.iY)
                     + (tClip.tLocation.iX - ptSurface->tBounds.tLocation.iX);
    ptView->hwStride = emb_2d_surface_get_stride(ptSurface);
    ptView->tBounds = tClip;
    return true;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_SURFACE_H */
