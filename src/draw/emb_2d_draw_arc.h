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

#ifndef EMB_2D_DRAW_ARC_H
#define EMB_2D_DRAW_ARC_H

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
} emb_2d_draw_arc_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  draw an anti-aliased arc into one surface
 * @param  ptSurface:   pointer to the surface
 * @param  tCenter:     centre in global coordinates
 * @param  iRadius:     mid-stroke radius in pixels, at least 1
 * @param  iStartAngle: first cut in degrees, 0 is +x, angles grow with +y
 * @param  iSweep:      angle covered from iStartAngle, 0 or 360 is a full ring
 * @param  ptDsc:       color, opacity and stroke width
 */
extern
void emb_2d_draw_arc(      emb_2d_surface_t      *ptSurface,
                           emb_2d_location_t      tCenter,
                           emb_2d_value_t         iRadius,
                           emb_2d_value_t         iStartAngle,
                           emb_2d_value_t         iSweep,
                     const emb_2d_draw_arc_dsc_t *ptDsc);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_ARC_H */
