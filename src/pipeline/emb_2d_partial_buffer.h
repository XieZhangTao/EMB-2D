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

#ifndef EMB_2D_PARTIAL_BUFFER
#define EMB_2D_PARTIAL_BUFFER

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_surface.h"
#include "./utility/emb_list.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/**
 * @brief  one partial-frame-buffer block: a pool linkage plus the surface it exposes
 * @note   Outside this module only tSurface is visible: the pipeline hands out
 *         &tSurface and takes it back with emb_2d_pfb_pipeline_release_surface(),
 *         which recovers the item from the surface address.
 * @note   hwStride is reset to zero on every acquire, i.e. the block is packed,
 *         each caller-provided buffer must hold one contiguous pixel block.
 *         A backend that needs padding can
 *         set it before rendering into the surface.
 */
typedef struct {
    emb_2d_surface_t tSurface;      /*!< the pixels and the screen area they cover */
    emb_list_t       tListNode;     /*!< linkage in the pool's free list           */
} emb_2d_pfb_item_t;

typedef struct {
    emb_list_t         tFreeList;   /*!< items not owned by anyone         */
    emb_2d_pfb_item_t *ptItems;     /*!< the item descriptors              */
} emb_2d_pfb_pool_t;

typedef struct {
    emb_2d_pfb_pool_t *ptPool;
    emb_2d_region_t    tDirtyRegion;
    emb_2d_location_t  tCursor;
    emb_2d_size_t      tPFBSize;
    emb_2d_size_t      tStripSize;
} emb_2d_pfb_pipeline_t;
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  initialize the pre-allocated item pool
 * @param  ptPool: pointer to the PFB item pool
 * @param  ptItems: pointer to the caller-provided item array
 * @param  wItemCount: number of items in the array
 * @note   Before calling, bind each item's tSurface.ptBuffer to a separate
 *         pixel buffer with at least tPFBSize.iWidth * tPFBSize.iHeight pixels
 *         for every pipeline using this pool.
 *         Items and pixel buffers must remain valid for the pool's lifetime.
 */
extern
void emb_2d_pfb_pool_init(emb_2d_pfb_pool_t *ptPool,
                          emb_2d_pfb_item_t *ptItems,
                          uint32_t wItemCount);

/**
 * @brief  acquire a PFB item from the pool
 * @param  ptPool: pointer to the PFB item pool
 * @return pointer to the acquired item, or NULL if the pool is exhausted
 */
extern
emb_2d_pfb_item_t *emb_2d_pfb_pool_acquire_item(emb_2d_pfb_pool_t *ptPool);

/**
 * @brief  release a PFB item back to the pool
 * @param  ptPool: pointer to the PFB item pool
 * @param  ptItem: pointer to the PFB item to release
 * @note   ptPool must be initialized and ptItem must be an item acquired from it.
 */
extern
void emb_2d_pfb_pool_release_item(emb_2d_pfb_pool_t *ptPool,
                                  emb_2d_pfb_item_t *ptItem);

/**
 * @brief  initialize a PFB pipeline with a shared item pool
 * @param  ptPipeline: pointer to the PFB pipeline
 * @param  ptPool:     pointer to the shared PFB item pool
 * @param  iPFBWidth:  positive pixel-buffer width
 * @param  iPFBHeight: positive pixel-buffer height
 * @note   Every buffer in the pool must hold at least iPFBWidth * iPFBHeight pixels.
 */
extern
void emb_2d_pfb_pipeline_init(emb_2d_pfb_pipeline_t *ptPipeline,
                              emb_2d_pfb_pool_t *ptPool,
                              emb_2d_value_t iPFBWidth,
                              emb_2d_value_t iPFBHeight);

/**
 * @brief  hand a new dirty region to the pipeline for slicing
 * @param  ptPipeline: pointer to the PFB pipeline
 * @param  ptRegion:   the dirty region to slice; copied, not referenced
 * @note   ptPipeline must be initialized and ptRegion must be non-NULL
 *         with positive width and height.
 * @note   Call it only after the previous region has been fully sliced, i.e.
 *         emb_2d_pfb_pipeline_acquire_surface() has returned FSM_OK for it.
 *         Replacing a region halfway would silently drop its unsliced part.
 */
extern
void emb_2d_pfb_pipeline_set_dirty_region(emb_2d_pfb_pipeline_t *ptPipeline,
                                          const emb_2d_region_t *ptRegion);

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
 * @note   ptPipeline must be initialized with a dirty region set by
 *         emb_2d_pfb_pipeline_set_dirty_region(), and pptSurfaceOut must point
 *         to writable storage.
 * @note   Both masks must equal a power-of-two alignment minus one. The PFB
 *         size and dirty-region edges must already satisfy that alignment.
 * @note   The returned surface lives inside a pool item, it is not a copy:
           ownership passes to the caller, who must return it with
           emb_2d_pfb_pipeline_release_surface() once the display backend has
           finished reading it. The pipeline keeps no ready/in-flight list;
           that state belongs to the scheduler.
 */
extern
emb_2d_fsm_t emb_2d_pfb_pipeline_acquire_surface(emb_2d_pfb_pipeline_t *ptPipeline,
                                                 emb_2d_surface_t     **pptSurfaceOut,
                                                 uint8_t chWidthAlignMask,
                                                 uint8_t chHeightAlignMask);

/**
 * @brief  return a surface obtained from emb_2d_pfb_pipeline_acquire_surface()
 * @param  ptPipeline: pointer to the PFB pipeline that handed out the surface
 * @param  ptSurface:  the surface to return; must not be used afterwards
 * @note   ptPipeline must be initialized and ptSurface must be a surface
 *         still held by the caller from this pipeline.
 */
extern
void emb_2d_pfb_pipeline_release_surface(emb_2d_pfb_pipeline_t *ptPipeline,
                                         emb_2d_surface_t      *ptSurface);
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_PARTIAL_BUFFER */
