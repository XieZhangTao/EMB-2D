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

#ifndef EMB_2D_DIRTY_REGION_H
#define EMB_2D_DIRTY_REGION_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_region.h"
#include "./utility/emb_list.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct{
    emb_2d_region_t  tRegion;         
    emb_list_t       tListNode;     
} emb_2d_dirty_region_item_t;

typedef struct {
    emb_list_t                 tFreeList;                            
    emb_2d_dirty_region_item_t *ptItems;
} emb_2d_dirty_region_pool_t;

typedef struct {
    emb_2d_dirty_region_pool_t *ptPool;        
    emb_list_t                  tPendingList; 
    emb_list_t                  tReadyList;     
} emb_2d_dirty_region_pipeline_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  initialize the pre-allocated item pool
 * @param  ptPool: pointer to the dirty-region item pool
 * @param  ptItems: pointer to the caller-provided item array
 * @param  wItemCount: number of items in the array
 * @note   The array must remain valid for the lifetime of the pool.
 */
extern
void emb_2d_dirty_region_pool_init(emb_2d_dirty_region_pool_t *ptPool,
                                   emb_2d_dirty_region_item_t *ptItems,
                                   uint32_t wItemCount);

/**
 * @brief  acquire a dirty-region item from the pre-allocated pool
 * @param  ptPool: pointer to the dirty-region item pool
 * @return pointer to the acquired item, or NULL if the pool is exhausted
 * @note   ptPool must point to an initialized pool.
 */
extern
emb_2d_dirty_region_item_t *emb_2d_dirty_region_pool_acquire_item(emb_2d_dirty_region_pool_t *ptPool);

/**
 * @brief  release a dirty-region item back to the pre-allocated pool
 * @param  ptPool: pointer to the dirty-region item pool
 * @param  ptItem: pointer to the item to release
 * @note   ptPool must be initialized and ptItem must be a detached item acquired from it.
 */
extern
void emb_2d_dirty_region_pool_release_item(emb_2d_dirty_region_pool_t *ptPool,
                                           emb_2d_dirty_region_item_t *ptItem);

/**
 * @brief  insert a dirty-region item into a list sorted by descending area
 * @param  ptItem: pointer to the item to insert
 * @param  ptList: pointer to the destination linked list
 * @note   ptItem must be detached and ptList must be initialized; neither may be NULL.
 * @note   Items are ordered from largest to smallest area so that the optimize
           pass can greedily merge the biggest regions first.
 */
extern
void emb_2d_dirty_region_list_insert_item_by_area_descending(emb_2d_dirty_region_item_t *ptItem,
                                                             emb_list_t *ptList);

/**
 * @brief  initialize a dirty-region pipeline with a shared item pool
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @param  ptPool:     pointer to the shared dirty-region item pool
 */
extern
void emb_2d_dirty_region_pipeline_init(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                       emb_2d_dirty_region_pool_t *ptPool);

/**
 * @brief  wrap a region into a dirty-region item and insert it into the
           pending list sorted by descending area
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @param  ptRegion:   pointer to the region to add as a pending item
 * @return true if the region was successfully added, false if the pool is
 *         exhausted
 * @note   ptPipeline must be initialized and ptRegion must be non-NULL
 *         with positive width and height.
 */
extern
bool emb_2d_dirty_region_pipeline_enqueue_pending_region(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                                         const emb_2d_region_t *ptRegion);

/**
 * @brief  wrap a region into a dirty-region item and insert it into the
           ready list sorted by descending area without optimization
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @param  ptRegion:   pointer to the region to add as a ready item
 * @return true if added, false if the region is invalid or the pool is exhausted
 * @note   ptPipeline must be initialized and ptRegion must be non-NULL.
 */
extern
bool emb_2d_dirty_region_pipeline_enqueue_ready_region(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                                       const emb_2d_region_t *ptRegion);

/**
 * @brief  pop one optimized dirty region from the pipeline and align it
 * @param  ptPipeline:         pointer to the dirty-region pipeline
 * @param  ptRegionOut:        pointer to the aligned output region
 * @param  chWidthAlignMask:   horizontal alignment mask; zero means one-pixel alignment
 * @param  chHeightAlignMask:  vertical alignment mask; zero means one-pixel alignment
 * @return true if a region was popped, false if the ready list is empty
 * @note   ptPipeline must be initialized and ptRegionOut must point to writable storage.
 * @note   Both masks must equal a power-of-two alignment minus one. The output
 *         region is expanded outwards to the requested alignment.
 */
extern
bool emb_2d_dirty_region_pipeline_dequeue_aligned_ready_region(emb_2d_dirty_region_pipeline_t *ptPipeline,
                                                               emb_2d_region_t *ptRegionOut,
                                                               uint8_t chWidthAlignMask,
                                                               uint8_t chHeightAlignMask);

/**
 * @brief  release all pending and ready items back to the shared pool
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @note   ptPipeline must point to an initialized pipeline.
 */
extern
void emb_2d_dirty_region_pipeline_recycle_all_items(emb_2d_dirty_region_pipeline_t *ptPipeline);

/**
 * @brief  optimize all pending dirty regions and move them into the ready list
 * @param  ptPipeline: pointer to the dirty-region pipeline
 * @note   ptPipeline must point to an initialized pipeline.
 * @note   Each pending region is compared against every ready region:
 *         - pending fully inside ready → the pending region is discarded
 *         - ready fully inside pending → the ready region is discarded
 *         - enclosure cost small enough → both are merged into one enclosure
 *         - edge-strip overlap → the strip is subtracted when the residual can
 *           still be represented by one rectangle
 */
extern
void emb_2d_dirty_region_pipeline_optimize_pending_regions(emb_2d_dirty_region_pipeline_t *ptPipeline);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DIRTY_REGION_H */
