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

#ifndef EMB_2D_DRAW_RECT_H
#define EMB_2D_DRAW_RECT_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_surface.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_color_t tFillColor;     
    emb_2d_color_t tBorderColor;  
    emb_2d_color_t tOutlineColor;  
    emb_2d_color_t tShadowColor;  

    uint8_t chFillOpacity;   
    uint8_t chBorderOpacity; 
    uint8_t chOutlineOpacity;
    uint8_t chShadowOpacity; 

    uint8_t chBorderWidth;    
    uint8_t chOutlineWidth;  
    uint8_t chShadowWidth;  

    uint8_t chRadius;        
    uint8_t chOutlinePadding; 
    uint8_t chShadowBlur;     
    int8_t  iShadowOffsetX;
    int8_t  iShadowOffsetY;
} emb_2d_draw_rect_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  draw a rectangle described by ptDsc into one surface
 * @param  ptSurface: pointer to the surface
 * @param  ptRegion:  the rectangle in global screen coordinates
 * @param  ptDsc:     fill, inward border, outward outline and shadow properties
 * @note   ptRegion is given in global screen coordinates and every layer is
 *         clipped to the surface on its own, so a rectangle that misses the surface
 *         is a no-op. Layers are painted in shadow / fill with border / outline
 *         order. Widths, padding and blur must not be negative, a negative
 *         radius is treated as zero. Rounded edges are anti-aliased with an A8
 *         coverage mask. RGB565 blends by opacity; other color depths write the
 *         color wherever the opacity is not zero. In cache mode every radius,
 *         including the ones grown by outline, shadow width and blur, must be
 *         <= EMB_2D_MASK_CACHE_MAX_RADIUS.
 */
extern
void emb_2d_draw_rect(      emb_2d_surface_t       *ptSurface,
                      const emb_2d_region_t        *ptRegion,
                      const emb_2d_draw_rect_dsc_t *ptDsc);
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_RECT_H */
