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

#ifndef EMB_2D_DRAW_IMAGE_H
#define EMB_2D_DRAW_IMAGE_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_surface.h"
#include "./image/emb_2d_image_dsc.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    const emb_2d_image_dsc_t *ptMask;
    emb_2d_color_t            tColor;
    uint8_t                   chOpacity;
} emb_2d_draw_image_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  draw an image of any format into one surface
 * @param  ptSurface:  pointer to the surface
 * @param  ptImage:    pointer to the image
 * @param  tLocation:  global location of the image's top-left pixel
 * @param  ptDsc:      color, opacity and optional mask
 * @note   A1..A8 images are coverage masks: they are painted in ptDsc->tColor,
 *         and the gray levels are their anti-aliased edge.
 *         RGB565, RGB565_KEY, RGB888, ARGB8888 and indexed images carry their
 *         own colors. RGB565_KEY skips pixels equal to the key. ARGB8888 and
 *         indexed images use the alpha of the pixel or palette entry.
 *         If ptDsc->ptMask is set (an A1..A8 image placed at
 *         the same top-left), it scales the coverage of a colour image: a pixel
 *         outside the mask is not drawn. It is ignored for A1..A8 images.
 *         Colour images need EMB_2D_COLOR_FORMAT == 16 and are not drawn
 *         otherwise. An RGB565 image with opacity 255 and no mask is copied
 *         row by row.
 */
extern
void emb_2d_draw_image(      emb_2d_surface_t        *ptSurface,
                       const emb_2d_image_dsc_t      *ptImage,
                             emb_2d_location_t        tLocation,
                       const emb_2d_draw_image_dsc_t *ptDsc);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_IMAGE_H */
