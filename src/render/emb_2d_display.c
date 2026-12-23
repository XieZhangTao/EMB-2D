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
static void emb_2d_display_invalidate_region(void                  *pContext,
                                             const emb_2d_region_t *ptRegion);

/*============================ IMPLEMENTATION ================================*/
emb_2d_display_t *emb_2d_display_get_default(void)
{
    return s_ptDefaultDisplay;
}

emb_2d_widget_t *emb_2d_display_get_default_root(void)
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
                                    emb_2d_value_t    iWidth,
                                    emb_2d_value_t    iHeight)
{
    emb_assert(NULL != ptDisplay);
    emb_assert(0 < iWidth && 0 < iHeight);

    if(    ptDisplay->tScreenPixels.iWidth == iWidth
        && ptDisplay->tScreenPixels.iHeight == iHeight)
    {
        return;
    }

    ptDisplay->tScreenPixels.iWidth  = iWidth;
    ptDisplay->tScreenPixels.iHeight = iHeight;

    if(NULL != ptDisplay->ptRoot)
    {
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
        emb_2d_debug_panels_resize(ptDisplay);
#endif
        emb_2d_display_invalidate_screen(ptDisplay);
    }
}

/**
 * @brief  Bind a root widget to the display and request a full redraw.
 * @param  ptDisplay: pointer to the display to configure
 * @param  ptRoot:    pointer to the root widget
 */
void emb_2d_display_bind_root(emb_2d_display_t *ptDisplay,
                              emb_2d_widget_t  *ptRoot)
{
    emb_assert(NULL != ptDisplay && NULL != ptRoot);

    if(NULL == s_ptDefaultDisplay)
    {
        s_ptDefaultDisplay = ptDisplay;
    }

    emb_2d_widget_class_t *ptOldRoot = (emb_2d_widget_class_t *)ptDisplay->ptRoot;
    if(    NULL != ptOldRoot
        && ptDisplay->ptRoot != ptRoot
        && ptOldRoot->ptContext == &ptDisplay->tWidgetContext)
    {
        ptOldRoot->ptContext = NULL;
    }

    ptDisplay->ptRoot = ptRoot;
    ptDisplay->tWidgetContext.ptScreenPixels = &ptDisplay->tScreenPixels;
    ptDisplay->tWidgetContext.pContext = ptDisplay;
    ptDisplay->tWidgetContext.pfnInvalidate = emb_2d_display_invalidate_region;
    ((emb_2d_widget_class_t *)ptRoot)->ptContext = &ptDisplay->tWidgetContext;
    emb_2d_display_invalidate_screen(ptDisplay);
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
                                   uint8_t           chWidthAlignMask,
                                   uint8_t           chHeightAlignMask)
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
void emb_2d_display_set_pfb_pipeline(emb_2d_display_t      *ptDisplay,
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
void emb_2d_display_set_dirty_region_pipeline(emb_2d_display_t               *ptDisplay,
                                              emb_2d_dirty_region_pipeline_t *ptPipeline)
{
    emb_assert(NULL != ptDisplay && NULL != ptPipeline);

    ptDisplay->ptDirtyRegionPipeline = ptPipeline;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  invalidate a region of the screen
 * @param  pContext: pointer to the display
 * @param  ptRegion: pointer to the region to invalidate
 */
static void emb_2d_display_invalidate_region(void                  *pContext,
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
    if(emb_2d_region_intersect(&tScreenRegion, ptRegion, &tDirtyRegion))
    {
        if(!emb_2d_dirty_region_pipeline_enqueue_pending_region(
                                                ptDisplay->ptDirtyRegionPipeline,
                                                &tDirtyRegion))
        {
            emb_2d_display_invalidate_screen(ptDisplay);
        }
    }
}

/*============================ END ===========================================*/
