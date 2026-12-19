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
#include "./render/emb_2d_display.h"
#include "./render/emb_2d_debug.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
static emb_2d_display_t *s_ptDefaultDisplay = NULL;

/*============================ PROTOTYPES ====================================*/
static void emb_2d_display_invalidate(void *pContext,
                                      const emb_2d_region_t *ptRegion);

/*============================ IMPLEMENTATION ================================*/
emb_2d_display_t *emb_2d_display_get_default(void)
{
    return s_ptDefaultDisplay;
}

emb_2d_widget_t *emb_2d_display_get_screen(void)
{
    return (NULL != s_ptDefaultDisplay) ? s_ptDefaultDisplay->ptRoot : NULL;
}

/**
 * @brief  set the screen dimensions in pixels before scheduling
 * @param  ptDisplay: pointer to the display to configure
 * @param  iWidth:    screen width in pixels; must be greater than zero
 * @param  iHeight:   screen height in pixels; must be greater than zero
 */
void emb_2d_display_set_screen_size(emb_2d_display_t *ptDisplay,
                                    emb_2d_value_t iWidth,
                                    emb_2d_value_t iHeight)
{
    emb_assert(NULL != ptDisplay);
    emb_assert(0 < iWidth && 0 < iHeight);

    ptDisplay->tScreenPixels.iWidth  = iWidth;
    ptDisplay->tScreenPixels.iHeight = iHeight;
}

/**
 * @brief  Bind the display context to the screen root widget.
 * @param  ptDisplay: pointer to the display to configure
 * @param  ptRoot:    pointer to the root widget
 */
void emb_2d_display_set_screen(emb_2d_display_t *ptDisplay,
                               emb_2d_widget_t  *ptRoot)
{
    emb_assert(NULL != ptDisplay && NULL != ptRoot);

    if(NULL == s_ptDefaultDisplay)
    {
        s_ptDefaultDisplay = ptDisplay;
    }

    ptDisplay->ptRoot = ptRoot;
    ptDisplay->tWidgetContext.ptScreenPixels = &ptDisplay->tScreenPixels;
    ptDisplay->tWidgetContext.pContext = ptDisplay;
    ptDisplay->tWidgetContext.pfnInvalidate = emb_2d_display_invalidate;
    ((emb_2d_widget_class_t *)ptRoot)->ptContext = &ptDisplay->tWidgetContext;
    ptDisplay->bIsFullScreenDirty = true;

#if EMB_2D_DEBUG_SHOW_FPS
    emb_2d_debug_fps_init(ptDisplay);
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_pool_init(ptDisplay);
#endif
}

void emb_2d_display_invalidate_screen(emb_2d_display_t *ptDisplay)
{
    emb_assert(NULL != ptDisplay);
    ptDisplay->bIsFullScreenDirty = true;
}

/**
 * @brief  set pixel alignment masks before scheduling
 * @param  ptDisplay: pointer to the display to configure
 * @param  chWidthAlignMask: horizontal alignment minus one; valid values: 0, 1, 3, 7
 * @param  chHeightAlignMask: vertical alignment minus one; valid values: 0, 1, 3, 7
 * @note   Masks 0, 1, 3, 7 mean alignment to 1, 2, 4, 8 pixels respectively.
 */
void emb_2d_display_set_align_mask(emb_2d_display_t *ptDisplay,
                                   uint8_t chWidthAlignMask,
                                   uint8_t chHeightAlignMask)
{
    emb_assert(NULL != ptDisplay);

    ptDisplay->u3WidthAlignMask  = chWidthAlignMask;
    ptDisplay->u3HeightAlignMask = chHeightAlignMask;
}

/**
 * @brief  bind an initialized PFB pipeline before scheduling
 * @param  ptDisplay:  pointer to the display to configure
 * @param  ptPipeline: pointer to the initialized PFB pipeline
 */
void emb_2d_display_set_pfb_pipeline(emb_2d_display_t *ptDisplay,
                                     emb_2d_pfb_pipeline_t *ptPipeline)
{
    emb_assert(NULL != ptDisplay && NULL != ptPipeline);

    ptDisplay->ptPFBPipeline = ptPipeline;
}

/**
 * @brief  bind an initialized dirty-region pipeline before scheduling
 * @param  ptDisplay:  pointer to the display to configure
 * @param  ptPipeline: pointer to the initialized dirty-region pipeline
 */
void emb_2d_display_set_dirty_region_pipeline(emb_2d_display_t *ptDisplay,
                                              emb_2d_dirty_region_pipeline_t *ptPipeline)
{
    emb_assert(NULL != ptDisplay && NULL != ptPipeline);

    ptDisplay->ptDirtyRegionPipeline = ptPipeline;
}

/**
 * @brief  collect visible, drawable widgets that intersect the current dirty region
 * @param  ptDisplay: pointer to the display whose dirty region is active
 */
void emb_2d_display_collect_dirty_widgets(emb_2d_display_t *ptDisplay)
{
    /* Reset the collect buffer. */
    ptDisplay->chDirtyWidgetCount = 0u;

    /* The dirty region is the one the PFB pipeline is currently slicing. */
    const emb_2d_region_t *ptDirtyRegion = &ptDisplay->ptPFBPipeline->tDirtyRegion;

    /* -----------------------------------------------------------------------
     * Iterative pre-order traversal.
     *
     * We keep a single "current" pointer and use the tree links directly:
     *   - On entering a node: process it, then descend to the first child.
     *   - When a node has no (more) children: move to the next sibling.
     *   - When there are no siblings: climb back to the parent and try its
     *     next sibling, until we escape past the root.
     *
     * To know the subtree boundary we stop climbing when we reach ptRoot's
     * own parent (which is NULL for a true root, or simply the node we must
     * not re-visit).
     * ---------------------------------------------------------------------- */

    emb_2d_widget_class_t *ptRoot = (emb_2d_widget_class_t *)ptDisplay->ptRoot;

    emb_2d_widget_class_t *ptCurrent = ptRoot;

    while (ptCurrent != NULL)
    {
        bool bDescend = false;

        /* Only process and descend if the widget is visible AND its region
           overlaps the dirty region. */
        if (    ptCurrent->bIsVisible
             && emb_2d_region_intersect_get(&ptCurrent->tRegion,
                                             ptDirtyRegion,
                                             NULL))
        {
            /* Store the pointer to this widget. */
            ptDisplay->ptDirtyWidgets[ptDisplay->chDirtyWidgetCount++] = ptCurrent;

            /* Descend into children if any exist. */
            if (!emb_list_is_empty(&ptCurrent->tChildrenList))
            {
                bDescend = true;
            }
        }

        if (bDescend)
        {
            /* Move to first child. */
            ptCurrent = list_entry(ptCurrent->tChildrenList.ptNext,
                                   emb_2d_widget_class_t,
                                   tTreeNode);
        }
        else
        {
            /* No children to descend into — advance to the next sibling or
               climb back up. */
            while (ptCurrent != ptRoot)
            {
                if (!emb_list_node_is_last(&ptCurrent->tTreeNode,
                                           &ptCurrent->ptParent->tChildrenList))
                {
                    /* There is a sibling: move to it and re-enter outer loop. */
                    ptCurrent = list_entry(ptCurrent->tTreeNode.ptNext,
                                           emb_2d_widget_class_t,
                                           tTreeNode);
                    break;
                }

                /* No siblings left at this level — climb to parent. */
                ptCurrent = ptCurrent->ptParent;
            }

            /* Exited past the root (or ran out of siblings at root level). */
            if (ptCurrent == ptRoot)
            {
                break;
            }
        }
    }
}

/**
 * @brief  draw the previously collected dirty widgets into a PFB surface
 * @param  ptDisplay: pointer to the display holding the current surface
 */
void emb_2d_display_draw_dirty_widgets(emb_2d_display_t *ptDisplay)
{
    const emb_2d_region_t *ptSurfaceBounds = &ptDisplay->ptCurrentSurface->tBounds;

    uint32_t wCount = ptDisplay->chDirtyWidgetCount;

    for (uint32_t i = 0u; i < wCount; i++)
    {
        emb_2d_widget_class_t *ptWidget = ptDisplay->ptDirtyWidgets[i];

        /* Skip widgets whose bounding box doesn't touch this PFB slice. */
        if (!emb_2d_region_intersect_get(&ptWidget->tRegion,
                                          ptSurfaceBounds,
                                          NULL))
        {
            continue;
        }

        emb_2d_widget_get_vtable(ptWidget->u8WidgetType)->pfnDraw((emb_2d_widget_t *)ptWidget,
                                                                   ptDisplay->ptCurrentSurface);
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

/*============================ LOCAL IMPLEMENTATION ==========================*/
static void emb_2d_display_invalidate(void *pContext,
                                      const emb_2d_region_t *ptRegion)
{
    emb_2d_display_t *ptDisplay = (emb_2d_display_t *)pContext;

    if(ptDisplay->bIsFullScreenDirty)
    {
        return;
    }

    emb_2d_region_t tScreenRegion, tDirtyRegion;
    tScreenRegion.tLocation.iX = 0;
    tScreenRegion.tLocation.iY = 0;
    tScreenRegion.tSize = ptDisplay->tScreenPixels;
    if(emb_2d_region_intersect_get(&tScreenRegion, ptRegion, &tDirtyRegion))
    {
        if(!emb_2d_dirty_region_pipeline_enqueue_pending_region(
                                                ptDisplay->ptDirtyRegionPipeline,
                                                &tDirtyRegion))
        {
            ptDisplay->bIsFullScreenDirty = true;
        }
    }
}

/*============================ END ===========================================*/
