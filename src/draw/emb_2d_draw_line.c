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
#include "./draw/emb_2d_draw_line.h"
#include "./mask/emb_2d_mask_line.h"
#include "./draw/emb_2d_draw_mask.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  draw an anti-aliased line segment with round caps into one surface
 * @param  ptSurface: pointer to the surface
 * @param  tStart:    first endpoint in global coordinates
 * @param  tEnd:      second endpoint in global coordinates
 * @param  ptDsc:     color, opacity and stroke width
 */
void emb_2d_draw_line(      emb_2d_surface_t       *ptSurface,
                            emb_2d_location_t       tStart,
                            emb_2d_location_t       tEnd,
                      const emb_2d_draw_line_dsc_t *ptDsc)
{
    emb_assert(NULL != ptSurface && NULL != ptDsc);

    emb_2d_mask_line_t  tLine;
    emb_2d_mask_shape_t tMask;

    emb_2d_mask_line_init(&tMask, &tLine, tStart, tEnd, ptDsc->chWidth);
    emb_2d_draw_mask(ptSurface, &tMask, ptDsc->tColor, ptDsc->chOpacity);
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
