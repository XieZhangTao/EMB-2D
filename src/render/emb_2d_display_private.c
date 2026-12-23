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

/*============================ INCLUDES ======================================*/
#include "./render/emb_2d_display_private.h"
#include "./widget/emb_2d_widget_private.h"
#include "./render/emb_2d_debug.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  collect visible widgets intersecting the current region in pre-order
 * @param  ptDisplay: pointer to the display whose dirty region is active
 */
void emb_2d_display_collect_widgets_for_region(emb_2d_display_t *ptDisplay)
{
    /* Reset the collect buffer. */
    ptDisplay->chDirtyWidgetCount = 0u;

    /* The dirty region is the one the PFB pipeline is currently slicing. */
    const emb_2d_region_t *ptDirtyRegion = &ptDisplay->ptPFBPipeline->tDirtyRegion;

    emb_2d_widget_class_t *ptRoot = (emb_2d_widget_class_t *)ptDisplay->ptRoot;
    emb_2d_widget_class_t *ptCurrent = ptRoot;
    while(NULL != ptCurrent)
    {
        bool bDescend = false;
        if(ptCurrent->bIsVisible)
        {
            if(emb_2d_region_intersect(&ptCurrent->tDrawBounds, ptDirtyRegion, NULL))
            {
                ptDisplay->ptDirtyWidgets[ptDisplay->chDirtyWidgetCount++] = ptCurrent;

                /* Only the layout rectangle admits children. A dirty outline
                   can require the parent alone. */
                bDescend = !emb_list_is_empty(&ptCurrent->tChildrenList)
                        && emb_2d_region_intersect(&ptCurrent->tRegion, ptDirtyRegion, NULL);
            }
        }
        ptCurrent = emb_2d_widget_tree_next_preorder(ptRoot, ptCurrent, bDescend);
    }
}

/**
 * @brief  draw the collected widgets and enabled overlays into the current PFB slice
 * @param  ptDisplay: pointer to the display holding the current surface
 */
void emb_2d_display_draw_current_slice(emb_2d_display_t *ptDisplay)
{
    const emb_2d_surface_t *ptSurface = ptDisplay->ptCurrentSurface;

    uint32_t wCount = ptDisplay->chDirtyWidgetCount;

    for (uint32_t i = 0u; i < wCount; i++)
    {
        emb_2d_widget_draw(ptDisplay->ptDirtyWidgets[i], ptSurface);
    }

#if EMB_2D_DEBUG_SHOW_DIRTY_REGIONS
    emb_2d_debug_draw_dirty_region(ptDisplay);
#endif
#if EMB_2D_DEBUG_SHOW_FPS
    emb_2d_debug_fps_draw(ptDisplay, ptDisplay->ptCurrentSurface);
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_pool_draw(ptDisplay, ptDisplay->ptCurrentSurface);
#endif
}

/*============================ END ===========================================*/
