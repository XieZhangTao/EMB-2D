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
#include "emb_2d_monitor.h"
#include "./render/emb_2d_display.h"
#include "./render/emb_2d_debug.h"
#include "./widget/emb_2d_widget.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/* Display state and configuration for monitor 0. */
static emb_2d_display_t s_tDisplay;

/* Tracks changed screen areas before they are sent to the display. */
static emb_2d_dirty_region_item_t s_tDirtyRegionItems[EMB_2D_DIRTY_REGION_POOL_SIZE];
static emb_2d_dirty_region_pool_t s_tDirtyRegionPool;
static emb_2d_dirty_region_pipeline_t s_tDirtyRegionPipeline;

/* Partial frame buffers used to submit screen regions incrementally. */
static emb_2d_pfb_item_t s_tPFBItems[EMB_2D_MONITOR0_PFB_COUNT];
static emb_2d_pfb_pool_t s_tPFBPool;
static emb_2d_pfb_pipeline_t s_tPFBPipeline;

/*============================ PROTOTYPES ====================================*/
static void emb_2d_monitor0_submit_pixels(emb_2d_value_t  tStartX,
                                          emb_2d_value_t  tStartY,
                                          emb_2d_value_t  tEndX,
                                          emb_2d_value_t  tEndY,
                                          emb_2d_color_t *ptPixelsBuffer);
static bool emb_2d_monitor0_sync_up(void);
static bool emb_2d_monitor0_frame_sync_up(void);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  Initialize monitor 0.
 */
void emb_2d_monitor0_init(void)
{
    /* Configure the display dimensions and pixel alignment. */
    emb_2d_display_set_screen_size(&s_tDisplay,
                                   EMB_2D_MONITOR0_WIDTH,
                                   EMB_2D_MONITOR0_HEIGHT);
    emb_2d_display_set_align_mask(&s_tDisplay,
                                  EMB_2D_MONITOR0_WIDTH_ALIGN_MASK,
                                  EMB_2D_MONITOR0_HEIGHT_ALIGN_MASK);

    /* Initialize the dirty-region tracking pipeline. */
    emb_2d_dirty_region_pool_init(&s_tDirtyRegionPool,
                                  s_tDirtyRegionItems,
                                  EMB_2D_DIRTY_REGION_POOL_SIZE);
    emb_2d_dirty_region_pipeline_init(&s_tDirtyRegionPipeline,
                                      &s_tDirtyRegionPool);
    emb_2d_display_set_dirty_region_pipeline(&s_tDisplay,
                                             &s_tDirtyRegionPipeline);
    
    /* Initialize the partial-frame-buffer (PFB) pipeline. */
    static emb_2d_color_t s_tPartialBuffer[EMB_2D_MONITOR0_PFB_COUNT]
                                          [EMB_2D_MONITOR0_PFB_WIDTH * EMB_2D_MONITOR0_PFB_HEIGHT];
    for(uint32_t i = 0; i < EMB_2D_MONITOR0_PFB_COUNT; i++) 
    {
        s_tPFBItems[i].tSurface.ptBuffer = s_tPartialBuffer[i];
    }
    emb_2d_pfb_pool_init(&s_tPFBPool,
                         s_tPFBItems,
                         EMB_2D_MONITOR0_PFB_COUNT);
    emb_2d_pfb_pipeline_init(&s_tPFBPipeline,
                             &s_tPFBPool,
                             EMB_2D_MONITOR0_PFB_WIDTH,
                             EMB_2D_MONITOR0_PFB_HEIGHT);
    emb_2d_display_set_pfb_pipeline(&s_tDisplay,
                                    &s_tPFBPipeline);

    /* Register the display pixel-transfer callbacks. */
    s_tDisplay.fnSubmit      = emb_2d_monitor0_submit_pixels;
    s_tDisplay.fnSyncUp      = emb_2d_monitor0_sync_up;
    s_tDisplay.fnFrameSyncUp = emb_2d_monitor0_frame_sync_up;

    /* Create an opaque root so each recycled slice is cleared before children draw. */
    emb_2d_widget_t *ptScreen = NULL;
    emb_2d_widget_create(container, NULL, ptScreen)
    {
        _->size.width         = s_tDisplay.tScreenPixels.iWidth;
        _->size.height        = s_tDisplay.tScreenPixels.iHeight;
        _->background.color   = 0x0000;
        _->background.opacity = 255;
    }
    emb_2d_display_bind_root(&s_tDisplay, ptScreen);

#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_panels_init(&s_tDisplay);
#endif
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  Start transferring a rectangular block of pixels to the panel.
 * @param  tStartX         Screen X coordinate of the leftmost column.
 * @param  tStartY         Screen Y coordinate of the top row.
 * @param  tEndX           Screen X coordinate of the last column (inclusive).
 * @param  tEndY           Screen Y coordinate of the last row (inclusive).
 * @param  ptPixelsBuffer  Packed source pixels in row-major order.
 * @note   The scheduler preserves the buffer until fnSyncUp() returns true.
 */
static void emb_2d_monitor0_submit_pixels(emb_2d_value_t  tStartX,
                                          emb_2d_value_t  tStartY,
                                          emb_2d_value_t  tEndX,
                                          emb_2d_value_t  tEndY,
                                          emb_2d_color_t *ptPixelsBuffer)
{
    /* TODO: Set the panel's address window, then send the pixels from
     *       ptPixelsBuffer using a blocking write or DMA.
     */
}

/**
 * @brief  Check whether the last pixel transfer has finished.
 * @retval true   The transfer is complete and the buffer can be reused.
 * @retval false  The transfer is still in progress.
 */
static bool emb_2d_monitor0_sync_up(void)
{
    /* TODO: For asynchronous transfers, poll the driver's completion flag
     *       without blocking. Keep returning true for synchronous writes.
     */
    return true;
}

/**
 * @brief  Check whether the panel is ready for the first slice of a frame.
 * @retval true   The scheduler may start sending the frame.
 * @retval false  The scheduler must wait for frame synchronization.
 */
static bool emb_2d_monitor0_frame_sync_up(void)
{
    /* TODO: Poll the panel's frame sync signal (e.g. TE) without blocking.
     *       Keep returning true if frame synchronization is disabled.
     */
    return true;
}

/*============================ END ===========================================*/
