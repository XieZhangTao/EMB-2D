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
#include "./render/emb_2d_debug.h"
#include "./widget/emb_2d_widget.h"
#include <string.h>
#if EMB_2D_DEBUG_SHOW_FPS && !__PERF_COUNTER__ && defined(_WIN32)
#   include <windows.h>
#endif

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/* Display state and configuration for monitor 0. */
static emb_2d_display_t s_tDisplay;
static emb_2d_color_t s_tFrameBuffer[EMB_2D_MONITOR0_WIDTH * EMB_2D_MONITOR0_HEIGHT];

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
#if EMB_2D_DEBUG_SHOW_FPS && !__PERF_COUNTER__ && defined(_WIN32)
uint32_t emb_get_ticks(void)
{
    return GetTickCount();
}
#endif

/**
 * @brief  Initialize the PC display and its rendering pipelines.
 */
emb_2d_display_t *emb_2d_monitor0_init(void)
{
    /* Live preview reuses the same display for successive pages. */
    memset(&s_tDisplay, 0, sizeof(s_tDisplay));
    emb_2d_display_set_screen_size(&s_tDisplay,
                                   EMB_2D_MONITOR0_WIDTH,
                                   EMB_2D_MONITOR0_HEIGHT);
    emb_2d_display_set_align_mask(&s_tDisplay,
                                  EMB_2D_MONITOR0_WIDTH_ALIGN_MASK,
                                  EMB_2D_MONITOR0_HEIGHT_ALIGN_MASK);

    /* Initialize the dirty-region pipeline */
    emb_2d_dirty_region_pool_init(&s_tDirtyRegionPool,
                                  s_tDirtyRegionItems,
                                  EMB_2D_DIRTY_REGION_POOL_SIZE);
    emb_2d_dirty_region_pipeline_init(&s_tDirtyRegionPipeline,
                                      &s_tDirtyRegionPool);
    emb_2d_display_set_dirty_region_pipeline(&s_tDisplay,
                                             &s_tDirtyRegionPipeline);

    /* Initialize the partial-frame-buffer pipeline */
    static emb_2d_color_t s_tPartialBuffer[EMB_2D_MONITOR0_PFB_COUNT]
                                          [EMB_2D_MONITOR0_PFB_WIDTH * EMB_2D_MONITOR0_PFB_HEIGHT];
    memset(s_tPartialBuffer, 0, sizeof(s_tPartialBuffer));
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

    /* Set the display's pixel-submit and sync-up functions */
    s_tDisplay.fnSubmit      = emb_2d_monitor0_submit_pixels;
    s_tDisplay.fnSyncUp      = emb_2d_monitor0_sync_up;
    s_tDisplay.fnFrameSyncUp = emb_2d_monitor0_frame_sync_up;

    /* An opaque root clears each recycled slice before its children draw. */
    emb_2d_widget_t *ptScreen = NULL;
    emb_2d_widget_create(container, NULL, ptScreen)
    {
        _->size.width         = s_tDisplay.tScreenPixels.iWidth;
        _->size.height        = s_tDisplay.tScreenPixels.iHeight;
        _->background.color   = 0x0000;
        _->background.opacity = 255;
    }
    if(NULL == ptScreen)
    {
        return NULL;
    }
    emb_2d_display_bind_root(&s_tDisplay, ptScreen);
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_panels_init(&s_tDisplay);
#endif

    return &s_tDisplay;
}

emb_2d_color_t *emb_2d_monitor0_get_framebuffer(void)
{
    return s_tFrameBuffer;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  Copy a packed pixel block into the PC framebuffer.
 * @param  tStartX, tStartY: top-left pixel of the block, in screen coordinates
 * @param  tEndX,   tEndY:   bottom-right pixel of the block, inclusive
 * @param  ptPixelsBuffer:   source pixels in row-major order
 */
static void emb_2d_monitor0_submit_pixels(emb_2d_value_t  tStartX,
                                          emb_2d_value_t  tStartY,
                                          emb_2d_value_t  tEndX,
                                          emb_2d_value_t  tEndY,
                                          emb_2d_color_t *ptPixelsBuffer)
{
    size_t nWidth = (size_t)(tEndX - tStartX + 1);
    for(emb_2d_value_t iY = tStartY; iY <= tEndY; iY++)
    {
        memcpy(&s_tFrameBuffer[(size_t)iY * EMB_2D_MONITOR0_WIDTH + tStartX],
               ptPixelsBuffer,
               nWidth * sizeof(*ptPixelsBuffer));
        ptPixelsBuffer += nWidth;
    }
}

/**
 * @brief  The synchronous copy completes before fnSubmit returns.
 */
static bool emb_2d_monitor0_sync_up(void)
{
    return true;
}

/**
 * @brief  The PC framebuffer has no panel synchronization delay.
 */
static bool emb_2d_monitor0_frame_sync_up(void)
{
    return true;
}

/*============================ END ===========================================*/
