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

#ifndef EMB_2D_DRAW_LINE_H
#define EMB_2D_DRAW_LINE_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_surface.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_color_t tColor;
    uint8_t        chWidth;
    uint8_t        chOpacity;
} emb_2d_draw_line_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  draw an anti-aliased line segment with round caps into one surface
 * @param  ptSurface: pointer to the surface
 * @param  tStart:    first endpoint in global coordinates
 * @param  tEnd:      second endpoint in global coordinates
 * @param  ptDsc:     color, opacity and stroke width
 */
extern
void emb_2d_draw_line(      emb_2d_surface_t       *ptSurface,
                            emb_2d_location_t       tStart,
                            emb_2d_location_t       tEnd,
                      const emb_2d_draw_line_dsc_t *ptDsc);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_LINE_H */
