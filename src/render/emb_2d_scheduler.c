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
#include "./render/emb_2d_scheduler.h"
#include "./render/emb_2d_display_private.h"
#include "./render/emb_2d_debug.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
#if EMB_2D_DEBUG_SHOW_FPS
/* Keep each timed section between scheduler waits. */
#   define EMB_2D_SCHEDULER_MEASURE(__DISPLAY)                                \
        emb_using(uint32_t wStartMs = emb_get_ticks(),                        \
                  (__DISPLAY)->tDebugFps.wBusyTimeMs += emb_get_ticks() - wStartMs)
#else
#   define EMB_2D_SCHEDULER_MEASURE(__DISPLAY)
#endif

/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static bool emb_2d_scheduler_load_next_dirty_region(emb_2d_display_t *ptDisplay);
static bool emb_2d_scheduler_try_reclaim_inflight(emb_2d_display_t *ptDisplay);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  start or resume one frame until it completes or must wait
 * @param  ptDisplay: display to advance
 * @retval FSM_OK the frame is fully transferred or there was nothing to draw
 * @retval FSM_ON_GOING waiting for frame sync or a pixel transfer to finish
 * @retval FSM_WAIT_FOR_RESOURCE waiting for a free PFB block
 * @note   Modify this display's widget tree only before the first call or
 *         after FSM_OK and before the next call. This includes creating,
 *         editing, deleting or reparenting widgets and rebinding the root.
 *         On either wait result, call again with the same display. The
 *         scheduler may retain widget pointers across calls until FSM_OK.
 */
emb_2d_fsm_t emb_2d_scheduler_step(emb_2d_display_t *ptDisplay)
{
    emb_assert(ptDisplay != NULL);
    emb_assert(NULL != ptDisplay->ptPFBPipeline);
    emb_assert(NULL != ptDisplay->ptDirtyRegionPipeline);

    emb_2d_fsm_t tFsm;

    EMB_PT_BEGIN(ptDisplay->chFsmState)

    if(ptDisplay->bIsFullScreenDirty)
    {
        emb_2d_dirty_region_pipeline_recycle_all_items(ptDisplay->ptDirtyRegionPipeline);

        emb_2d_region_t tFullScreenRegion;
        tFullScreenRegion.tLocation.iX  = 0;
        tFullScreenRegion.tLocation.iY  = 0;
        tFullScreenRegion.tSize.iWidth  = ptDisplay->tScreenPixels.iWidth;
        tFullScreenRegion.tSize.iHeight = ptDisplay->tScreenPixels.iHeight;
        emb_2d_dirty_region_pipeline_enqueue_ready_region(ptDisplay->ptDirtyRegionPipeline,
                                                          &tFullScreenRegion);
        ptDisplay->bIsFullScreenDirty = false;
    }
    else
    {
        emb_2d_dirty_region_pipeline_prepare_regions(ptDisplay->ptDirtyRegionPipeline);
    }

#if EMB_2D_DEBUG_SHOW_FPS
    emb_2d_debug_fps_update(ptDisplay);
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_pool_update(ptDisplay);
#endif

    if(!emb_2d_scheduler_load_next_dirty_region(ptDisplay))
    {
        EMB_PT_RETURN(FSM_OK);
    }

#if EMB_2D_DEBUG_SHOW_FPS
    ptDisplay->bIsDebugOnly = ptDisplay->bIsDebugRegion;
#endif

    /* Start flushing only on the panel's frame sync (e.g. TE) so the
       first slice is not written over the line being scanned out. */
    if(NULL != ptDisplay->fnFrameSyncUp)
    {
        EMB_PT_WAIT_UNTIL(ptDisplay->fnFrameSyncUp());
    }

    emb_assert(NULL != ptDisplay->ptRoot);

    do {
        /* Collect pass: walk the widget tree once per dirty region and store
           every visible widget that overlaps the region into a flat pointer
           array.  The subsequent per-slice draw pass only iterates that array
           instead of re-walking the whole tree for every PFB block.
           The previous region's last slice may still be on the bus; this pass
           does not touch pixels, so it overlaps with that transfer. */
        EMB_2D_SCHEDULER_MEASURE(ptDisplay)
        {
            emb_2d_display_collect_widgets_for_region(ptDisplay);
        }

        do {
            /* Re-run on every resume until a PFB block is free. A finished
               transfer is reclaimed first, otherwise a pool of one block
               would wait for a release that only happens after this step. */
            EMB_PT_WAIT_FOR_RES_UNTIL(
                FSM_WAIT_FOR_RESOURCE != tFsm,
                emb_2d_scheduler_try_reclaim_inflight(ptDisplay);
                tFsm = emb_2d_pfb_pipeline_acquire_surface(ptDisplay->ptPFBPipeline,
                                                           &ptDisplay->ptCurrentSurface,
                                                           ptDisplay->u3WidthAlignMask,
                                                           ptDisplay->u3HeightAlignMask)
            );
            ptDisplay->bIsLastSlice = (FSM_OK == tFsm);
            emb_assert(NULL != ptDisplay->ptCurrentSurface);

            /* Draw pass: for each collected widget, draw only the intersection
               of its bounding box with the current PFB surface. While this
               runs, the previous slice (if any) is still being sent, which is
               what a second PFB block buys. */
            EMB_2D_SCHEDULER_MEASURE(ptDisplay)
            {
                emb_2d_display_draw_current_slice(ptDisplay);
            }

            /* The bus carries one transfer at a time: wait for the previous
               slice to finish before submitting the one just drawn. */
            EMB_PT_WAIT_UNTIL(emb_2d_scheduler_try_reclaim_inflight(ptDisplay));

            const emb_2d_surface_t *ptSurface = ptDisplay->ptCurrentSurface;

            EMB_2D_SCHEDULER_MEASURE(ptDisplay)
            {
                ptDisplay->fnSubmit(ptSurface->tBounds.tLocation.iX,
                                    ptSurface->tBounds.tLocation.iY,
                                    ptSurface->tBounds.tLocation.iX + ptSurface->tBounds.tSize.iWidth  - 1,
                                    ptSurface->tBounds.tLocation.iY + ptSurface->tBounds.tSize.iHeight - 1,
                                    ptSurface->ptBuffer);
            }

            /* Keep the submitted block in flight until
               fnSyncUp() reports the transfer finished. */
            ptDisplay->ptInflightSurface = ptDisplay->ptCurrentSurface;
            ptDisplay->ptCurrentSurface  = NULL;
        } while(!ptDisplay->bIsLastSlice);
    } while(emb_2d_scheduler_load_next_dirty_region(ptDisplay));

    /* The frame is flushed only when its last slice has left the bus. */
    EMB_PT_WAIT_UNTIL(emb_2d_scheduler_try_reclaim_inflight(ptDisplay));

#if EMB_2D_DEBUG_SHOW_FPS
    if(!ptDisplay->bIsDebugOnly)
    {
        ptDisplay->tDebugFps.wFrameCount++;
    }
#endif

    EMB_PT_END()

    return FSM_OK;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  move the next ready dirty region into the PFB pipeline
 * @param  ptDisplay: pointer to the display
 * @return true if a region was loaded, false if none is ready
 * @note   The region is copied into the PFB pipeline, so it survives the
 *         scheduler's yields even though it is dequeued into a local here.
 */
static bool emb_2d_scheduler_load_next_dirty_region(emb_2d_display_t *ptDisplay)
{
    emb_2d_region_t tDirtyRegion;

    bool bReady = emb_2d_dirty_region_pipeline_dequeue_aligned_ready_region(
        ptDisplay->ptDirtyRegionPipeline, &tDirtyRegion,
        ptDisplay->u3WidthAlignMask, ptDisplay->u3HeightAlignMask);

    bool bIsDebugRegion = false;
#if EMB_2D_DEBUG_SHOW_FPS
    if(bReady)
    {
        emb_2d_debug_fps_region_loaded(ptDisplay, &tDirtyRegion);
    }
    else
    {
        bReady = emb_2d_debug_fps_take_region(ptDisplay, &tDirtyRegion,
                                              ptDisplay->u3WidthAlignMask,
                                              ptDisplay->u3HeightAlignMask);
        bIsDebugRegion = bReady;
    }
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    if(bReady)
    {
        emb_2d_debug_pool_region_loaded(ptDisplay, &tDirtyRegion);
    }
    else
    {
        bReady = emb_2d_debug_pool_take_region(ptDisplay, &tDirtyRegion,
                                               ptDisplay->u3WidthAlignMask,
                                               ptDisplay->u3HeightAlignMask);
        bIsDebugRegion = bReady;
    }
#endif
    ptDisplay->bIsDebugRegion = bIsDebugRegion;

    if(!bReady)
    {
        return false;
    }

    emb_2d_pfb_pipeline_set_dirty_region(ptDisplay->ptPFBPipeline, &tDirtyRegion);
    return true;
}

/**
 * @brief  try to reclaim the in-flight PFB block
 * @param  ptDisplay: pointer to the display
 * @return true  if the block was reclaimed (transfer done) or there was
 *               nothing to reclaim (ptInflightSurface was already NULL)
 *         false if the transfer is still running
 * @note   Only call this when you intend to trigger the side-effect of
 *         releasing the block. For a read-only idle check, test
 *         ptInflightSurface == NULL directly.
 */
static bool emb_2d_scheduler_try_reclaim_inflight(emb_2d_display_t *ptDisplay)
{
    if(NULL == ptDisplay->ptInflightSurface)
    {
        return true;
    }

    if(!ptDisplay->fnSyncUp())
    {
        return false;
    }

    emb_2d_pfb_pipeline_release_surface(ptDisplay->ptPFBPipeline,
                                         ptDisplay->ptInflightSurface);
    ptDisplay->ptInflightSurface = NULL;
    return true;
}

/*============================ END ===========================================*/
