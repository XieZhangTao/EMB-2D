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

#ifndef EMB_2D_DISPLAY_PRIVATE_H
#define EMB_2D_DISPLAY_PRIVATE_H

/*============================ INCLUDES ======================================*/
#include "./render/emb_2d_display.h"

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
 * @brief  collect visible widgets intersecting the current region in pre-order
 * @param  ptDisplay: pointer to the display whose dirty region is active
 */
extern
void emb_2d_display_collect_widgets_for_region(emb_2d_display_t *ptDisplay);

/**
 * @brief  draw the collected widgets and enabled overlays into the current PFB slice
 * @param  ptDisplay: pointer to the display holding the current surface
 */
extern
void emb_2d_display_draw_current_slice(emb_2d_display_t *ptDisplay);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DISPLAY_PRIVATE_H */
