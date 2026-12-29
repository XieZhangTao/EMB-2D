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

#ifndef EMB_2D_DRAW_MASK_H
#define EMB_2D_DRAW_MASK_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_surface.h"
#include "./mask/emb_2d_mask.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  paint one color through a generic A8 mask into one surface
 * @param  ptSurface: pointer to the surface
 * @param  ptMask:    pointer to the mask; its tBounds are in global coordinates
 * @param  tColor:    color painted where the mask covers
 * @param  chOpacity: overall opacity, multiplied with the mask coverage
 * @note   A visible mask must provide fnGetRowCoverage. fnGetCandidateSpan
 *         is optional. Only mask pixels inside the surface are queried.
 *         Coverage and opacity are combined before blending in the configured
 *         surface format. No heap allocation is used.
 */
extern
void emb_2d_draw_mask(      emb_2d_surface_t    *ptSurface,
                      const emb_2d_mask_shape_t *ptMask,
                            emb_2d_color_t       tColor,
                            uint8_t              chOpacity);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_MASK_H */
