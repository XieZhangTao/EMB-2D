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

#ifndef EMB_2D_DEBUG_H
#define EMB_2D_DEBUG_H

/*============================ INCLUDES ======================================*/
#include "./render/emb_2d_display.h"

#if (EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL) \
    && !EMB_2D_WIDGET_ENABLE_LABEL
#   error "Debug overlays require EMB_2D_WIDGET_ENABLE_LABEL"
#endif

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
/** Initialize enabled display-owned labels during monitor setup. */
extern
void emb_2d_debug_panels_init(emb_2d_display_t *ptDisplay);

/** Reposition existing labels without allocating any new widgets. */
extern
void emb_2d_debug_panels_resize(emb_2d_display_t *ptDisplay);
#endif

#if EMB_2D_DEBUG_SHOW_DIRTY_REGIONS
/** Outline the dirty region being refreshed on the destination surface. */
extern
void emb_2d_debug_draw_dirty_region(emb_2d_display_t *ptDisplay);
#endif

#if EMB_2D_DEBUG_SHOW_FPS
/** Create the FPS overlay label from the widget pool. */
extern
void emb_2d_debug_fps_init(emb_2d_display_t *ptDisplay);

/** Refresh the FPS overlay text when the sampling window has elapsed. */
extern
void emb_2d_debug_fps_update(emb_2d_display_t *ptDisplay);

/** Draw the FPS overlay onto a surface. */
extern
void emb_2d_debug_fps_draw(emb_2d_display_t *ptDisplay,
                           emb_2d_surface_t *ptSurface);

/** Clear the pending overlay dirty flag when ptRegion covers the overlay. */
extern
void emb_2d_debug_fps_region_loaded(      emb_2d_display_t *ptDisplay,
                                    const emb_2d_region_t  *ptRegion);

/** Take the pending overlay dirty region, if any. */
extern
bool emb_2d_debug_fps_take_region(emb_2d_display_t *ptDisplay,
                                  emb_2d_region_t  *ptRegion,
                                  uint8_t           chWidthAlignMask,
                                  uint8_t           chHeightAlignMask);
#endif

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
/** Create the widget pool overlay label from the widget pool. */
extern
void emb_2d_debug_pool_init(emb_2d_display_t *ptDisplay);

/** Refresh the widget pool overlay text when the allocation count changes. */
extern
void emb_2d_debug_pool_update(emb_2d_display_t *ptDisplay);

/** Draw the widget pool overlay onto a surface. */
extern
void emb_2d_debug_pool_draw(emb_2d_display_t *ptDisplay,
                            emb_2d_surface_t *ptSurface);

/** Clear the pending overlay dirty flag when ptRegion covers the overlay. */
extern
void emb_2d_debug_pool_region_loaded(      emb_2d_display_t *ptDisplay,
                                     const emb_2d_region_t  *ptRegion);

/** Take the pending overlay dirty region, if any. */
extern
bool emb_2d_debug_pool_take_region(emb_2d_display_t *ptDisplay,
                                   emb_2d_region_t  *ptRegion,
                                   uint8_t           chWidthAlignMask,
                                   uint8_t           chHeightAlignMask);
#endif

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DEBUG_H */
