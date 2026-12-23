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
#include "./pipeline/emb_2d_partial_buffer.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static emb_2d_pfb_item_t *emb_2d_pfb_pool_acquire_item(emb_2d_pfb_pool_t *ptPool);
static void emb_2d_pfb_pool_release_item(emb_2d_pfb_pool_t *ptPool,
                                         emb_2d_pfb_item_t *ptItem);
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  initialize the pre-allocated item pool
 * @param  ptPool: pointer to the PFB item pool
 * @param  ptItems: pointer to the caller-provided item array with pixel buffers bound
 * @param  wItemCount: number of items in the array
 * @note   Items and their pixel buffers must remain valid for the pool's lifetime.
 */
void emb_2d_pfb_pool_init(emb_2d_pfb_pool_t *ptPool,
                          emb_2d_pfb_item_t *ptItems,
                          uint32_t           wItemCount)
{
    emb_assert(NULL != ptPool && NULL != ptItems);

    ptPool->ptItems = ptItems;
    emb_list_init(&ptPool->tFreeList);
    for(uint32_t i = 0; i < wItemCount; i++)
    {
        emb_assert(NULL != ptPool->ptItems[i].tSurface.ptBuffer);
        ptPool->ptItems[i].tSurface.hwStride = 0;
        emb_2d_region_init(&ptPool->ptItems[i].tSurface.tBounds, 0, 0, 0, 0);

        emb_list_init(&ptPool->ptItems[i].tListNode);
        emb_list_node_insert_tail(&ptPool->ptItems[i].tListNode,
                                  &ptPool->tFreeList);
    }
    EMB_LOG_INFO(
        PFB,
        "Initialized PFB pool with %lu pre-allocated items",
        (unsigned long)wItemCount
    );
}

/**
 * @brief  initialize a PFB pipeline with a shared item pool
 * @param  ptPipeline: pointer to the PFB pipeline
 * @param  ptPool:     pointer to the shared PFB item pool
 * @param  iPFBWidth:  positive pixel-buffer width
 * @param  iPFBHeight: positive pixel-buffer height
 * @note   Every buffer in the pool must hold at least iPFBWidth * iPFBHeight pixels.
 */
void emb_2d_pfb_pipeline_init(emb_2d_pfb_pipeline_t *ptPipeline,
                              emb_2d_pfb_pool_t     *ptPool,
                              emb_2d_value_t         iPFBWidth,
                              emb_2d_value_t         iPFBHeight)
{
    emb_assert(NULL != ptPipeline && NULL != ptPool);
    emb_assert(0 < iPFBWidth && 0 < iPFBHeight);

    ptPipeline->ptPool = ptPool;
    emb_2d_region_init(&ptPipeline->tDirtyRegion, 0, 0, 0, 0);
    ptPipeline->tCursor.iX         = 0;
    ptPipeline->tCursor.iY         = 0;
    ptPipeline->tStripSize.iWidth  = 0;
    ptPipeline->tStripSize.iHeight = 0;
    ptPipeline->tPFBSize.iWidth    = iPFBWidth;
    ptPipeline->tPFBSize.iHeight   = iPFBHeight;
}

/**
 * @brief  hand a new dirty region to the pipeline for slicing
 * @param  ptPipeline: pointer to the PFB pipeline
 * @param  ptRegion:   the dirty region to slice; copied, not referenced
 * @note   Call it only after the previous region has been fully sliced, i.e.
 *         emb_2d_pfb_pipeline_acquire_surface() has returned FSM_OK for it.
 *         Replacing a region halfway would silently drop its unsliced part.
 */
void emb_2d_pfb_pipeline_set_dirty_region(emb_2d_pfb_pipeline_t *ptPipeline,
                                          const emb_2d_region_t *ptRegion)
{
    emb_assert(    (0 < ptRegion->tSize.iWidth)
                && (0 < ptRegion->tSize.iHeight));

    /* The cursor is back at the origin only once the previous region is done:
       mid-region it always points past the first slice. */
    emb_assert(    (0 == ptPipeline->tCursor.iX)
                && (0 == ptPipeline->tCursor.iY));

    ptPipeline->tDirtyRegion = *ptRegion;
}

/**
 * @brief  acquire a drawable surface covering the next slice of the current
           dirty region
 * @param  ptPipeline:         pointer to the PFB pipeline
 * @param  pptSurfaceOut:      receives the surface on success; set to NULL when
 *                             FSM_WAIT_FOR_RESOURCE is returned
 * @param  chWidthAlignMask:   horizontal alignment mask; zero means one-pixel alignment
 * @param  chHeightAlignMask:  vertical alignment mask; zero means one-pixel alignment
 * @return FSM_ON_GOING while more slices remain, FSM_OK for the last slice,
           or FSM_WAIT_FOR_RESOURCE when no PFB block is available
 * @note   An alignment mask is the alignment minus one. The PFB size and the
           dirty-region edges must already satisfy the required alignment; the
           masks are only used to align the derived slice size.
 * @note   The returned surface lives inside a pool item, it is not a copy:
           ownership passes to the caller, who must return it with
           emb_2d_pfb_pipeline_release_surface() once the display backend has
           finished reading it. The pipeline keeps no ready/in-flight list;
           that state belongs to the scheduler.
 */
emb_2d_fsm_t emb_2d_pfb_pipeline_acquire_surface(emb_2d_pfb_pipeline_t *ptPipeline,
                                                 emb_2d_surface_t     **pptSurfaceOut,
                                                 uint8_t                chWidthAlignMask,
                                                 uint8_t                chHeightAlignMask)
{
    /* Written up front so a WAIT_FOR_RESOURCE return never exposes garbage. */
    *pptSurfaceOut = NULL;

    emb_2d_pfb_item_t *ptItem = emb_2d_pfb_pool_acquire_item(ptPipeline->ptPool);
    if(NULL == ptItem)
    {
        return FSM_WAIT_FOR_RESOURCE;
    }

    emb_2d_surface_t *ptSurface = &ptItem->tSurface;

    /* A previous owner may have padded the rows: start packed again. */
    ptSurface->hwStride = 0;

    if(    (0 == ptPipeline->tCursor.iX)
        && (0 == ptPipeline->tCursor.iY))
    {
        /* Starting a new dirty region: derive its strip size */
        uint32_t wPFBPixelCapacity = (uint32_t)ptPipeline->tPFBSize.iWidth
                                   * (uint32_t)ptPipeline->tPFBSize.iHeight;

        uint32_t wDirtyWidth              = (uint32_t)ptPipeline->tDirtyRegion.tSize.iWidth;
        uint32_t wMaxFullWidthStripHeight = wPFBPixelCapacity / wDirtyWidth;

        wMaxFullWidthStripHeight &= ~(uint32_t)chHeightAlignMask;

        if(wMaxFullWidthStripHeight)
        {
            /* Prefer horizontal strips covering the full dirty-region width */
            uint32_t wDirtyHeight = (uint32_t)ptPipeline->tDirtyRegion.tSize.iHeight;
            uint32_t wStripHeight = MIN(wDirtyHeight, wMaxFullWidthStripHeight);

            ptPipeline->tStripSize.iWidth  = ptPipeline->tDirtyRegion.tSize.iWidth;
            ptPipeline->tStripSize.iHeight = (emb_2d_value_t)wStripHeight;
        }
        else
        {
            /* One aligned full-width line does not fit into the PFB: cut the
               dirty region into blocks row by row from left to right */
            uint32_t wStripHeight = MIN((uint32_t)ptPipeline->tPFBSize.iHeight,
                                        (uint32_t)ptPipeline->tDirtyRegion.tSize.iHeight);
            uint32_t wStripWidth  = wPFBPixelCapacity / wStripHeight;

            wStripWidth &= ~(uint32_t)chWidthAlignMask;

            ptPipeline->tStripSize.iWidth  = (emb_2d_value_t)MIN(wDirtyWidth, wStripWidth);
            ptPipeline->tStripSize.iHeight = (emb_2d_value_t)wStripHeight;
        }
    }

    emb_2d_value_t iRemainingWidth  = ptPipeline->tDirtyRegion.tSize.iWidth
                                    - ptPipeline->tCursor.iX;
    emb_2d_value_t iRemainingHeight = ptPipeline->tDirtyRegion.tSize.iHeight
                                    - ptPipeline->tCursor.iY;

    ptSurface->tBounds.tLocation.iX = ptPipeline->tDirtyRegion.tLocation.iX
                                    + ptPipeline->tCursor.iX;
    ptSurface->tBounds.tLocation.iY = ptPipeline->tDirtyRegion.tLocation.iY
                                    + ptPipeline->tCursor.iY;

    ptSurface->tBounds.tSize.iWidth  = MIN(ptPipeline->tStripSize.iWidth,
                                           iRemainingWidth);
    ptSurface->tBounds.tSize.iHeight = MIN(ptPipeline->tStripSize.iHeight,
                                           iRemainingHeight);

    if(ptSurface->tBounds.tSize.iWidth == iRemainingWidth)
    {
        /* Current row finished: wrap the cursor to the start of the next row */
        ptPipeline->tCursor.iX = 0;
        ptPipeline->tCursor.iY += ptSurface->tBounds.tSize.iHeight;
    }
    else
    {
        ptPipeline->tCursor.iX += ptSurface->tBounds.tSize.iWidth;
    }

    /* The surface is ready to draw into: hand ownership to the caller. */
    *pptSurfaceOut = ptSurface;

    if(ptPipeline->tCursor.iY == ptPipeline->tDirtyRegion.tSize.iHeight)
    {
        /* The whole dirty region has been sliced: reset the cursor */
        ptPipeline->tCursor.iX = 0;
        ptPipeline->tCursor.iY = 0;
        return FSM_OK;
    }
    return FSM_ON_GOING;
}

/**
 * @brief  return a surface obtained from emb_2d_pfb_pipeline_acquire_surface()
 * @param  ptPipeline: pointer to the PFB pipeline that handed out the surface
 * @param  ptSurface:  the surface to return; must not be used afterwards
 */
void emb_2d_pfb_pipeline_release_surface(emb_2d_pfb_pipeline_t *ptPipeline,
                                         emb_2d_surface_t      *ptSurface)
{
    emb_2d_pfb_item_t *ptItem = container_of(ptSurface, emb_2d_pfb_item_t, tSurface);

    emb_2d_pfb_pool_release_item(ptPipeline->ptPool, ptItem);
}

/*============================ LOCAL IMPLEMENTATION ==========================*/

/**
 * @brief  acquire a PFB item from the pool
 * @param  ptPool: pointer to the PFB item pool
 * @return pointer to the acquired item, or NULL if the pool is exhausted
 */
static emb_2d_pfb_item_t *emb_2d_pfb_pool_acquire_item(emb_2d_pfb_pool_t *ptPool)
{
    emb_2d_pfb_item_t *ptItem = NULL;
    if(!emb_list_is_empty(&ptPool->tFreeList))
    {
        ptItem = list_entry(ptPool->tFreeList.ptNext,
                            emb_2d_pfb_item_t,
                            tListNode);
        emb_list_node_delete(&ptItem->tListNode);
        EMB_LOG_INFO(
            PFB,
            "Acquired PFB item at address:[%p]",
            ptItem
        );
    }
    return ptItem;
}

/**
 * @brief  release a PFB item back to the pool
 * @param  ptPool: pointer to the PFB item pool
 * @param  ptItem: pointer to the PFB item to release
 */
static void emb_2d_pfb_pool_release_item(emb_2d_pfb_pool_t *ptPool,
                                         emb_2d_pfb_item_t *ptItem)
{
    emb_list_node_insert_tail(&ptItem->tListNode, &ptPool->tFreeList);
    EMB_LOG_INFO(
        PFB,
        "Released PFB item at address:[%p]",
        ptItem
    );
}

/*============================ END ===========================================*/
