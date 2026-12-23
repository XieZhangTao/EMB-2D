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
#include "./pipeline/emb_2d_dirty_region.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static emb_2d_dirty_region_item_t *emb_2d_dirty_region_pool_acquire_item(emb_2d_dirty_region_pool_t *ptPool);
static void emb_2d_dirty_region_pool_release_item(emb_2d_dirty_region_pool_t *ptPool,
                                                  emb_2d_dirty_region_item_t *ptItem);
static void emb_2d_dirty_region_queue_insert(emb_2d_dirty_region_item_t *ptItem,
                                             emb_list_t                 *ptList);
#if EMB_2D_DIRTY_REGION_OPTIMIZE
static void emb_2d_dirty_region_subtract_top_bottom_strip(const emb_2d_region_t *ptRegion,
                                                          const emb_2d_region_t *ptOverlap,
                                                                emb_2d_region_t *ptRegionOut);
static void emb_2d_dirty_region_subtract_left_right_strip(const emb_2d_region_t *ptRegion,
                                                          const emb_2d_region_t *ptOverlap,
                                                                emb_2d_region_t *ptRegionOut);

#endif
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  initialize the pre-allocated item pool
 * @param  ptPool: pointer to the dirty-region item pool
 * @param  ptItems: pointer to the caller-provided item array
 * @param  wItemCount: number of items in the array
 * @note   The array must remain valid for the lifetime of the pool.
 */
void emb_2d_dirty_region_pool_init(emb_2d_dirty_region_pool_t *ptPool,
                                   emb_2d_dirty_region_item_t *ptItems,
                                   uint32_t                    wItemCount)
{
    emb_assert(NULL != ptPool && NULL != ptItems);

    ptPool->ptItems = ptItems;
    emb_list_init(&ptPool->tFreeList);
    for(uint32_t i = 0; i < wItemCount; i++)
    {
        emb_list_init(&ptPool->ptItems[i].tListNode);
        emb_list_node_insert_tail(&ptPool->ptItems[i].tListNode,
                                  &ptPool->tFreeList);
    }
    EMB_LOG_INFO(
        DIRTY_REGION,
        "Initialized dirty region pool with %lu pre-allocated items",
        (unsigned long)wItemCount
    );
}

/**
 * @brief  initialize a dirty-region pipeline with a shared item pool
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @param  ptPool:     pointer to the shared dirty-region item pool
 */
void emb_2d_dirty_region_pipeline_init(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                       emb_2d_dirty_region_pool_t     *ptPool)
{
    emb_assert(NULL != ptPipeline && NULL != ptPool);

    ptPipeline->ptPool = ptPool;
    emb_list_init(&ptPipeline->tPendingList);
    emb_list_init(&ptPipeline->tReadyList);
}

/**
 * @brief  enqueue a region in the pending list
 * @note   EMB_2D_DIRTY_REGION_OPTIMIZE selects descending area order when
 *         enabled and insertion order (tail insertion) when disabled.
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @param  ptRegion:   pointer to the region to add as a pending item
 * @return true if the region was successfully added, false if the pool is
 *         exhausted
 * @note   The region width and height must both be greater than zero.
 */
bool emb_2d_dirty_region_pipeline_enqueue_pending_region(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                                         const emb_2d_region_t          *ptRegion)
{
    emb_2d_dirty_region_item_t *ptItem = emb_2d_dirty_region_pool_acquire_item(ptPipeline->ptPool);
    if(NULL == ptItem)
    {
        return false;
    }

    ptItem->tRegion = *ptRegion;
    emb_2d_dirty_region_queue_insert(ptItem, &ptPipeline->tPendingList);
    return true;
}

/**
 * @brief  enqueue a region in the ready list without merging
 * @note   EMB_2D_DIRTY_REGION_OPTIMIZE selects descending area order when
 *         enabled and insertion order (tail insertion) when disabled.
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @param  ptRegion:   pointer to the region to add as a ready item
 * @return true if added, false if the region is invalid or the pool is exhausted
 */
bool emb_2d_dirty_region_pipeline_enqueue_ready_region(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                                       const emb_2d_region_t          *ptRegion)
{
    if(     ptRegion->tSize.iWidth  <= 0
        || ptRegion->tSize.iHeight <= 0 )
    {
        return false;
    }

    emb_2d_dirty_region_item_t *ptItem = emb_2d_dirty_region_pool_acquire_item(ptPipeline->ptPool);
    if(NULL == ptItem)
    {
        return false;
    }

    ptItem->tRegion = *ptRegion;
    emb_2d_dirty_region_queue_insert(ptItem, &ptPipeline->tReadyList);
    return true;
}

/**
 * @brief  pop one optimized dirty region from the pipeline and align it
 * @param  ptPipeline:         pointer to the dirty-region pipeline
 * @param  ptRegionOut:        pointer to the aligned output region
 * @param  chWidthAlignMask:   horizontal alignment mask; zero means one-pixel alignment
 * @param  chHeightAlignMask:  vertical alignment mask; zero means one-pixel alignment
 * @return true if a region was popped, false if the ready list is empty
 * @note   An alignment mask is the alignment minus one. The output region is
           expanded outwards so that its start and end coordinates are aligned.
 */
bool emb_2d_dirty_region_pipeline_dequeue_aligned_ready_region(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                                               emb_2d_region_t                *ptRegionOut,
                                                               uint8_t                         chWidthAlignMask,
                                                               uint8_t                         chHeightAlignMask)
{
    emb_list_t *ptNode = ptPipeline->tReadyList.ptNext;
    if(ptNode == &ptPipeline->tReadyList)
    {
        return false;
    }

    emb_2d_dirty_region_item_t *ptItem = list_entry(ptNode,
                                                    emb_2d_dirty_region_item_t,
                                                    tListNode);
    *ptRegionOut = ptItem->tRegion;
    emb_2d_region_align_outward(ptRegionOut, chWidthAlignMask, chHeightAlignMask);
    emb_list_node_delete(&ptItem->tListNode);
    emb_2d_dirty_region_pool_release_item(ptPipeline->ptPool, ptItem);
    return true;
}

/**
 * @brief  release all pending and ready items back to the shared pool
 * @param  ptPipeline: pointer to the dirty-region pipeline
 */
void emb_2d_dirty_region_pipeline_recycle_all_items(emb_2d_dirty_region_pipeline_t *ptPipeline)
{
    while(!emb_list_is_empty(&ptPipeline->tPendingList))
    {
        emb_2d_dirty_region_item_t *ptItem = list_entry(ptPipeline->tPendingList.ptNext,
                                                        emb_2d_dirty_region_item_t,
                                                        tListNode);
        emb_list_node_delete(&ptItem->tListNode);
        emb_2d_dirty_region_pool_release_item(ptPipeline->ptPool, ptItem);
    }

    while(!emb_list_is_empty(&ptPipeline->tReadyList))
    {
        emb_2d_dirty_region_item_t *ptItem = list_entry(ptPipeline->tReadyList.ptNext,
                                                        emb_2d_dirty_region_item_t,
                                                        tListNode);
        emb_list_node_delete(&ptItem->tListNode);
        emb_2d_dirty_region_pool_release_item(ptPipeline->ptPool, ptItem);
    }
}

/**
 * @brief  move pending dirty regions into the ready list
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @note   With optimization disabled, move all pending regions unchanged.
 *         Otherwise compare each pending region against every ready region.
 *         - pending fully inside ready → the pending region is discarded
 *         - ready fully inside pending → the ready region is discarded
 *         - enclosure cost small enough → both are merged into one enclosure
 *         - edge-strip overlap → the strip is subtracted when the residual can
 *           still be represented by one rectangle
 */
void emb_2d_dirty_region_pipeline_prepare_regions(emb_2d_dirty_region_pipeline_t *ptPipeline)
{
    emb_list_t *ptPendingList = &ptPipeline->tPendingList;
    emb_list_t *ptReadyList   = &ptPipeline->tReadyList;

#if EMB_2D_DIRTY_REGION_OPTIMIZE
    emb_list_t *ptPendingNode;
    emb_list_t *ptReadyNode;

    int32_t  iPendingLeft;
    int32_t  iPendingTop;
    int32_t  iPendingRight;
    int32_t  iPendingBottom;
    uint32_t wPendingArea;

LABEL_TAKE_NEXT_PENDING:
    ptPendingNode = ptPendingList->ptNext;
    if(ptPendingNode == ptPendingList)
    {
        /* No more pending regions to process */
        return;
    }

    emb_2d_dirty_region_item_t *ptPendingItem = list_entry(ptPendingNode,
                                                           emb_2d_dirty_region_item_t,
                                                           tListNode);

LABEL_REFRESH_PENDING_BOUNDS:
    iPendingLeft   = ptPendingItem->tRegion.tLocation.iX;
    iPendingTop    = ptPendingItem->tRegion.tLocation.iY;
    iPendingRight  = iPendingLeft
                   + ptPendingItem->tRegion.tSize.iWidth;
    iPendingBottom = iPendingTop
                   + ptPendingItem->tRegion.tSize.iHeight;
    wPendingArea   = (uint32_t)ptPendingItem->tRegion.tSize.iHeight
                   * (uint32_t)ptPendingItem->tRegion.tSize.iWidth;

LABEL_RESTART_READY_SCAN:
    ptReadyNode = ptReadyList->ptNext;
    
LABEL_CONTINUE_READY_SCAN:
    while(ptReadyNode != ptReadyList)
    {
        emb_2d_dirty_region_item_t *ptReadyItem = list_entry(ptReadyNode,
                                                             emb_2d_dirty_region_item_t,
                                                             tListNode);

        int32_t iReadyLeft   = ptReadyItem->tRegion.tLocation.iX;
        int32_t iReadyTop    = ptReadyItem->tRegion.tLocation.iY;
        int32_t iReadyRight  = iReadyLeft
                             + ptReadyItem->tRegion.tSize.iWidth;
        int32_t iReadyBottom = iReadyTop
                             + ptReadyItem->tRegion.tSize.iHeight;
        uint32_t wReadyArea  = (uint32_t)ptReadyItem->tRegion.tSize.iHeight
                             * (uint32_t)ptReadyItem->tRegion.tSize.iWidth;

        /* Phase 1: containment check — discard the fully-covered region */
        do
        {
            if(    iPendingLeft   >= iReadyLeft
                && iPendingTop    >= iReadyTop
                && iPendingRight  <= iReadyRight
                && iPendingBottom <= iReadyBottom)
            {
                /* The pending region is fully covered by the ready region, discard it */
                emb_list_node_delete(&ptPendingItem->tListNode);
                emb_2d_dirty_region_pool_release_item(ptPipeline->ptPool, ptPendingItem);
                goto LABEL_TAKE_NEXT_PENDING;
            }
            if(    iReadyLeft   >= iPendingLeft
                && iReadyTop    >= iPendingTop
                && iReadyRight  <= iPendingRight
                && iReadyBottom <= iPendingBottom)
            {
                /* The pending region fully contains the ready region, drop the
                   ready region and keep scanning the remaining ready regions. */
                emb_list_t *ptReadyNext = ptReadyNode->ptNext;
                emb_list_node_delete(&ptReadyItem->tListNode);
                emb_2d_dirty_region_pool_release_item(ptPipeline->ptPool, ptReadyItem);
                ptReadyNode = ptReadyNext;
                goto LABEL_CONTINUE_READY_SCAN;
            }
        }while(0);

        /* Phase 2: merge by minimal enclosure if the overhead is small enough */
        do{
            int32_t iEnclosureLeft   = MIN(iPendingLeft, iReadyLeft);
            int32_t iEnclosureTop    = MIN(iPendingTop, iReadyTop);
            int32_t iEnclosureRight  = MAX(iPendingRight, iReadyRight);
            int32_t iEnclosureBottom = MAX(iPendingBottom, iReadyBottom);
            int32_t iEnclosureWidth  = iEnclosureRight - iEnclosureLeft;
            int32_t iEnclosureHeight = iEnclosureBottom - iEnclosureTop;

            if(    iEnclosureWidth  <= 0
                || iEnclosureHeight <= 0)
            {
                break;
            }

            uint32_t wEnclosureArea = (uint32_t)iEnclosureHeight
                                    * (uint32_t)iEnclosureWidth;
            uint32_t wSeparateArea = wPendingArea + wReadyArea;
            bool bShouldMerge = wEnclosureArea < (wSeparateArea + EMB_2D_ENCLOSURE_MERGE_THRESHOLD);

            /* The enclosure is not much larger than the sum of the pending and
               ready regions, merge them. */
            if(bShouldMerge)
            {
                emb_2d_region_t tEnclosureRegion;
                tEnclosureRegion.tLocation.iX  = (emb_2d_value_t)iEnclosureLeft;
                tEnclosureRegion.tLocation.iY  = (emb_2d_value_t)iEnclosureTop;
                tEnclosureRegion.tSize.iWidth  = (emb_2d_value_t)iEnclosureWidth;
                tEnclosureRegion.tSize.iHeight = (emb_2d_value_t)iEnclosureHeight;

                ptPendingItem->tRegion.tLocation = tEnclosureRegion.tLocation;
                ptPendingItem->tRegion.tSize     = tEnclosureRegion.tSize;

                emb_list_node_delete(&ptReadyItem->tListNode);
                emb_2d_dirty_region_pool_release_item(ptPipeline->ptPool, ptReadyItem);

                goto LABEL_REFRESH_PENDING_BOUNDS;
            }
        }while(0);

        /* Phase 3: edge-strip overlap — subtract the strip when the residual
           can still be represented by one rectangle */
        do{
            emb_2d_region_t tOverlapRegion, tResidualRegion;
            bool bIsPendingResidualValid = false;
            bool bIsReadyResidualValid = false;

            int32_t iOverlapLeft   = MAX(iPendingLeft, iReadyLeft);
            int32_t iOverlapTop    = MAX(iPendingTop, iReadyTop);
            int32_t iOverlapRight  = MIN(iPendingRight, iReadyRight);
            int32_t iOverlapBottom = MIN(iPendingBottom, iReadyBottom);

            if(    iOverlapLeft >= iOverlapRight
                || iOverlapTop  >= iOverlapBottom)
            {
                break;
            }

            tOverlapRegion.tLocation.iX  = (emb_2d_value_t)iOverlapLeft;
            tOverlapRegion.tLocation.iY  = (emb_2d_value_t)iOverlapTop;
            tOverlapRegion.tSize.iWidth  = (emb_2d_value_t)(iOverlapRight - iOverlapLeft);
            tOverlapRegion.tSize.iHeight = (emb_2d_value_t)(iOverlapBottom - iOverlapTop);

            bool bPendingXInsideReady = false;
            bool bReadyXInsidePending = false;
            bool bPendingYInsideReady = false;
            bool bReadyYInsidePending = false;

            if(iPendingLeft < iReadyLeft)
            {
                if(iPendingRight >= iReadyRight)
                {
                    bReadyXInsidePending = true;
                }
            }
            else if(iPendingLeft > iReadyLeft)
            {
                if(iPendingRight <= iReadyRight)
                {
                    bPendingXInsideReady = true;
                }
            }
            else
            {
                if(iPendingRight <= iReadyRight)
                {
                    bPendingXInsideReady = true;
                }
                else
                {
                    bReadyXInsidePending = true;
                }
            }

            if(iPendingTop < iReadyTop)
            {
                if(iPendingBottom >= iReadyBottom)
                {
                    bReadyYInsidePending = true;
                }
            }
            else if(iPendingTop > iReadyTop)
            {
                if(iPendingBottom <= iReadyBottom)
                {
                    bPendingYInsideReady = true;
                }
            }
            else
            {
                if(iPendingBottom <= iReadyBottom)
                {
                    bPendingYInsideReady = true;
                }
                else
                {
                    bReadyYInsidePending = true;
                }
            }

            if(bPendingXInsideReady)
            {
                if(!bReadyYInsidePending)
                {
                    emb_2d_dirty_region_subtract_top_bottom_strip(&ptPendingItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsPendingResidualValid = true;
                }
                else if(   iPendingLeft  == iReadyLeft
                        || iPendingRight == iReadyRight)
                {
                    emb_2d_dirty_region_subtract_left_right_strip(&ptReadyItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsReadyResidualValid = true;
                }
            }
            else if(bReadyXInsidePending)
            {
                if(!bPendingYInsideReady)
                {
                    emb_2d_dirty_region_subtract_top_bottom_strip(&ptReadyItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsReadyResidualValid = true;
                }
                else if(   iPendingLeft  == iReadyLeft
                        || iPendingRight == iReadyRight)
                {
                    emb_2d_dirty_region_subtract_left_right_strip(&ptPendingItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsPendingResidualValid = true;
                }
            }
            else if(bPendingYInsideReady)
            {
                if(!bReadyXInsidePending)
                {
                    emb_2d_dirty_region_subtract_left_right_strip(&ptPendingItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsPendingResidualValid = true;
                }
                else if(   iPendingTop    == iReadyTop
                        || iPendingBottom == iReadyBottom)
                {
                    emb_2d_dirty_region_subtract_top_bottom_strip(&ptReadyItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsReadyResidualValid = true;
                }
            }
            else if(bReadyYInsidePending)
            {
                if(!bPendingXInsideReady)
                {
                    emb_2d_dirty_region_subtract_left_right_strip(&ptReadyItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsReadyResidualValid = true;
                }
                else if(   iPendingTop    == iReadyTop
                        || iPendingBottom == iReadyBottom)
                {
                    emb_2d_dirty_region_subtract_top_bottom_strip(&ptPendingItem->tRegion,
                                                                  &tOverlapRegion,
                                                                  &tResidualRegion);
                    bIsPendingResidualValid = true;
                }
            }

            if(bIsPendingResidualValid)
            {
                emb_list_node_delete(&ptPendingItem->tListNode);
                ptPendingItem->tRegion.tLocation = tResidualRegion.tLocation;
                ptPendingItem->tRegion.tSize     = tResidualRegion.tSize;
                emb_2d_dirty_region_queue_insert(ptPendingItem, ptPendingList);
                goto LABEL_TAKE_NEXT_PENDING;
            }

            if(bIsReadyResidualValid)
            {
                emb_list_node_delete(&ptReadyItem->tListNode);
                ptReadyItem->tRegion.tLocation = tResidualRegion.tLocation;
                ptReadyItem->tRegion.tSize     = tResidualRegion.tSize;
                emb_2d_dirty_region_queue_insert(ptReadyItem, ptReadyList);
                goto LABEL_RESTART_READY_SCAN;
            }
        }while(0);

        ptReadyNode = ptReadyNode->ptNext;
    }

    emb_list_node_delete(&ptPendingItem->tListNode);
    emb_2d_dirty_region_queue_insert(ptPendingItem, ptReadyList);
    goto LABEL_TAKE_NEXT_PENDING;
#else
    while(!emb_list_is_empty(ptPendingList))
    {
        emb_list_node_move_to_tail(ptPendingList->ptNext, ptReadyList);
    }
#endif
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  acquire a dirty-region item from the pre-allocated pool
 * @param  ptPool: pointer to the dirty-region item pool
 * @return pointer to the acquired item, or NULL if the pool is exhausted
 */
static emb_2d_dirty_region_item_t *emb_2d_dirty_region_pool_acquire_item(emb_2d_dirty_region_pool_t *ptPool)
{
    emb_2d_dirty_region_item_t *ptItem = NULL;
    if(!emb_list_is_empty(&ptPool->tFreeList))
    {
        ptItem = list_entry(ptPool->tFreeList.ptNext,
                            emb_2d_dirty_region_item_t,
                            tListNode);
        emb_list_node_delete(&ptItem->tListNode);
    }
    return ptItem;
}

/**
 * @brief  release a dirty-region item back to the pre-allocated pool
 * @param  ptPool: pointer to the dirty-region item pool
 * @param  ptItem: pointer to the item to release
 */
static void emb_2d_dirty_region_pool_release_item(emb_2d_dirty_region_pool_t *ptPool,
                                                  emb_2d_dirty_region_item_t *ptItem)
{
    emb_list_node_insert_tail(&ptItem->tListNode, &ptPool->tFreeList);
}

/**
 * @brief  insert a dirty-region item into the pending or ready queue
 * @param  ptItem: pointer to the item to insert
 * @param  ptList: pointer to the destination linked list
 * @note   With EMB_2D_DIRTY_REGION_OPTIMIZE enabled, insert by descending
 *         area and preserve insertion order for equal areas. Otherwise,
 *         append to the tail so items remain in insertion order.
 */
static void emb_2d_dirty_region_queue_insert(emb_2d_dirty_region_item_t *ptItem,
                                             emb_list_t                 *ptList)
{
#if EMB_2D_DIRTY_REGION_OPTIMIZE
    uint32_t wItemArea = (uint32_t)ptItem->tRegion.tSize.iHeight
                       * (uint32_t)ptItem->tRegion.tSize.iWidth;

    emb_list_t *ptNode = NULL;
    for(ptNode = ptList->ptNext; ptNode != ptList; ptNode = ptNode->ptNext)
    {
        emb_2d_dirty_region_item_t *ptCurrent = list_entry(ptNode,
                                                           emb_2d_dirty_region_item_t,
                                                           tListNode);
        uint32_t wCurrentArea = (uint32_t)ptCurrent->tRegion.tSize.iHeight
                              * (uint32_t)ptCurrent->tRegion.tSize.iWidth;

        if(wItemArea > wCurrentArea)
        {
            _emb_list_add(&ptItem->tListNode, ptNode->ptPrev, ptNode);
            return;
        }
    }
#endif

    emb_list_node_insert_tail(&ptItem->tListNode, ptList);
}

#if EMB_2D_DIRTY_REGION_OPTIMIZE
/**
 * @brief  subtract the top or bottom overlapping strip from a region (shrinks height)
 * @param  ptRegion:    pointer to the original region
 * @param  ptOverlap:   pointer to the overlapping region to subtract
 * @param  ptRegionOut: pointer to receive the non-overlapping residual region
 * @note   Assumes ptOverlap is fully contained within ptRegion and shares
           the same X extent.  When the top edges align the top strip is removed;
           otherwise the bottom strip is removed.
 */
static void emb_2d_dirty_region_subtract_top_bottom_strip(const emb_2d_region_t *ptRegion,
                                                          const emb_2d_region_t *ptOverlap,
                                                                emb_2d_region_t *ptRegionOut)
{
    *ptRegionOut = *ptRegion;
    if(ptRegion->tLocation.iY == ptOverlap->tLocation.iY)
    {
        /* Overlap is at the top edge */
        ptRegionOut->tLocation.iY  += ptOverlap->tSize.iHeight;
        ptRegionOut->tSize.iHeight -= ptOverlap->tSize.iHeight;
    }
    else
    {
        /* Overlap is at the bottom edge */
        ptRegionOut->tSize.iHeight -= ptOverlap->tSize.iHeight;
    }
}

/**
 * @brief  subtract the left or right overlapping strip from a region (shrinks width)
 * @param  ptRegion:    pointer to the original region
 * @param  ptOverlap:   pointer to the overlapping region to subtract
 * @param  ptRegionOut: pointer to receive the non-overlapping residual region
 * @note   Assumes ptOverlap is fully contained within ptRegion and shares
           the same Y extent.  When the left edges align the left strip is removed;
           otherwise the right strip is removed.
 */
static void emb_2d_dirty_region_subtract_left_right_strip(const emb_2d_region_t *ptRegion,
                                                          const emb_2d_region_t *ptOverlap,
                                                                emb_2d_region_t *ptRegionOut)
{
    *ptRegionOut = *ptRegion;
    if(ptRegion->tLocation.iX == ptOverlap->tLocation.iX)
    {
        /* Overlap is at the left edge */
        ptRegionOut->tLocation.iX += ptOverlap->tSize.iWidth;
        ptRegionOut->tSize.iWidth -= ptOverlap->tSize.iWidth;
    }
    else
    {
        /* Overlap is at the right edge */
        ptRegionOut->tSize.iWidth -= ptOverlap->tSize.iWidth;
    }
}
#endif
/*============================ END ===========================================*/
