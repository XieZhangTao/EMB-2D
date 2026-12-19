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

#ifndef EMB_2D_DISPLAY_H
#define EMB_2D_DISPLAY_H

/*============================ INCLUDES ======================================*/
#include "./pipeline/emb_2d_dirty_region.h"
#include "./pipeline/emb_2d_partial_buffer.h"
#include "./widget/emb_2d_widget_class.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
#if EMB_2D_DEBUG_SHOW_FPS
typedef struct {
    emb_2d_widget_t *ptLabel;      /*!< bottom-right overlay label from the widget pool */
    char             chText[sizeof("FPS 4294967295\nCPU 100%")];
    uint32_t         wTimestamp;   /*!< start of the sampling window in milliseconds */
    uint32_t         wFrameCount;  /*!< application frames completed in this window */
    uint32_t         wBusyTimeMs;  /*!< active rendering time in this window */
    uint32_t         wFps;         /*!< last measured frame rate */
    uint8_t          chCpuUsage;   /*!< active rendering time as a percentage of elapsed time */
    bool             bIsDirty;     /*!< overlay needs to be redrawn */
} emb_2d_debug_fps_t;
#endif

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
typedef struct {
    emb_2d_widget_t *ptLabel;      /*!< bottom-left overlay label from the widget pool */
    char             chText[sizeof("WIDGETS\n4294967295/4294967295")];
    uint32_t         wUsed;        /*!< last displayed application widget count */
    bool             bIsDirty;     /*!< overlay needs to be redrawn */
} emb_2d_debug_pool_t;
#endif

/**
 * @brief  start sending a block of pixels to the panel
 * @param  tStartX, tStartY: top-left pixel of the block, in screen coordinates
 * @param  tEndX,   tEndY:   bottom-right pixel of the block, inclusive
 * @param  ptPixelsBuffer:   the pixels, row-major and packed; the scheduler
 *                           keeps the buffer untouched until fnSyncUp() reports
 *                           the transfer finished
 */
typedef void (*emb_2d_display_submit_pixels)(emb_2d_value_t  tStartX,
                                             emb_2d_value_t  tStartY,
                                             emb_2d_value_t  tEndX,
                                             emb_2d_value_t  tEndY,
                                             emb_2d_color_t *ptPixelsBuffer);
/**
 * @brief  poll the transfer started by the last fnSubmit
 * @return true once that transfer has finished and its buffer may be reused;
 *         the scheduler calls it only while a transfer is in flight
 */
typedef bool (*emb_2d_display_sync_up)(void);

/**
 * @brief  poll whether a new frame may start being flushed; must not block
 * @return true when the panel's frame-sync condition (e.g. TE) is met,
 *         false while the scheduler should keep waiting
 * @note   Called before the first slice of a frame that has dirty regions,
 *         not before every slice. This checks frame timing, not completion
 *         of the pixel transfer reported by fnSyncUp(). Set fnFrameSyncUp
 *         to NULL to skip frame synchronization.
 */
typedef bool (*emb_2d_display_frame_sync_up)(void);

typedef struct {
    emb_2d_size_t                   tScreenPixels;                              /*!< the screen's physical size, in pixels                                    */
    emb_2d_widget_context_t         tWidgetContext;                              /*!< screen size and invalidation callback shared with the widget tree       */
    emb_2d_widget_t                *ptRoot;                                     /*!< root widget of the widget tree; covers the full screen                   */
    emb_2d_surface_t               *ptCurrentSurface;                           /*!< the surface being drawn into, NULL once it has been submitted            */
    emb_2d_surface_t               *ptInflightSurface;                          /*!< the surface the driver is sending, NULL when the bus is idle             */
    emb_2d_dirty_region_pipeline_t *ptDirtyRegionPipeline;                      /*!< the externally owned dirty-region pipeline                               */
    emb_2d_pfb_pipeline_t          *ptPFBPipeline;                              /*!< the externally owned partial-frame-buffer pipeline                       */
    emb_2d_widget_class_t          *ptDirtyWidgets[EMB_2D_WIDGET_POOL_SIZE];    /*!< drawable widgets for the current dirty region; filled by the collect
                                                                                     pass once per region, consumed by every PFB slice's draw pass            */
    uint8_t                         chDirtyWidgetCount;                         /*!< number of valid entries in ptDirtyWidgets                                */
    uint8_t                         u3WidthAlignMask   : 3;                     /*!< horizontal alignment mask; zero means one-pixel alignment                */
    uint8_t                         u3HeightAlignMask  : 3;                     /*!< vertical alignment mask; zero means one-pixel alignment                  */
    uint8_t                         bIsLastSlice       : 1;                     /*!< the current surface is the last slice of its dirty region                */
    uint8_t                         bIsFullScreenDirty : 1;                     /*!< the current dirty region covers the whole screen                         */
    uint8_t                         chReserved;                                 /*!< reserved for future use                                                  */
    uint8_t                         chFsmState;                                 /*!< the scheduler's protothread state                                        */
    bool                            bIsDebugRegion;                             /*!< the active dirty region belongs to a debug overlay                       */
#if EMB_2D_DEBUG_SHOW_FPS
    emb_2d_debug_fps_t              tDebugFps;                                  /*!< FPS/CPU overlay state                                                    */
    bool                            bIsDebugOnly;                               /*!< no application regions in this frame                                     */
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_pool_t             tDebugPool;                                 /*!< widget pool overlay state                                                */
#endif
    emb_2d_display_submit_pixels    fnSubmit;                                   /*!< the driver's pixel-submit function                                       */
    emb_2d_display_sync_up          fnSyncUp;                                   /*!< the driver's sync-up function                                            */
    emb_2d_display_frame_sync_up    fnFrameSyncUp;                              /*!< the driver's frame-sync-up function; returns true once a new frame
                                                                                     may start being flushed (e.g. on TE signal)                              */
} emb_2d_display_t;
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  Get the first display assigned a screen.
 * @return The default display, or NULL if no root has been bound.
 */
extern
emb_2d_display_t *emb_2d_display_get_default(void);

/**
 * @brief  Get the current root widget of the default display.
 * @return The root widget to use as a parent, or NULL before display setup.
 */
extern
emb_2d_widget_t *emb_2d_display_get_screen(void);

/**
 * @brief  Set the root widget that serves as the display screen.
 * @param  ptDisplay: pointer to the display to configure
 * @param  ptRoot:    pointer to the root widget
 */
extern
void emb_2d_display_set_screen(emb_2d_display_t *ptDisplay,
                               emb_2d_widget_t  *ptRoot);

/**
 * @brief  Mark the entire screen for redraw on the next frame.
 * @param  ptDisplay: display to redraw
 */
extern
void emb_2d_display_invalidate_screen(emb_2d_display_t *ptDisplay);

/**
 * @brief  set the screen dimensions in pixels before scheduling
 * @param  ptDisplay: pointer to the display to configure
 * @param  iWidth:    screen width in pixels; must be greater than zero
 * @param  iHeight:   screen height in pixels; must be greater than zero
 */
extern
void emb_2d_display_set_screen_size(emb_2d_display_t *ptDisplay,
                                    emb_2d_value_t iWidth,
                                    emb_2d_value_t iHeight);

/**
 * @brief  set pixel alignment masks before scheduling
 * @param  ptDisplay: pointer to the display to configure
 * @param  chWidthAlignMask: horizontal alignment minus one; valid values: 0, 1, 3, 7
 * @param  chHeightAlignMask: vertical alignment minus one; valid values: 0, 1, 3, 7
 * @note   Masks 0, 1, 3, 7 mean alignment to 1, 2, 4, 8 pixels respectively.
 */
extern
void emb_2d_display_set_align_mask(emb_2d_display_t *ptDisplay,
                                   uint8_t chWidthAlignMask,
                                   uint8_t chHeightAlignMask);

/**
 * @brief  bind an initialized PFB pipeline before scheduling
 * @param  ptDisplay:  pointer to the display to configure
 * @param  ptPipeline: pointer to the initialized PFB pipeline
 */
extern
void emb_2d_display_set_pfb_pipeline(emb_2d_display_t *ptDisplay,
                                     emb_2d_pfb_pipeline_t *ptPipeline);

/**
 * @brief  bind an initialized dirty-region pipeline before scheduling
 * @param  ptDisplay:  pointer to the display to configure
 * @param  ptPipeline: pointer to the initialized dirty-region pipeline
 */
extern
void emb_2d_display_set_dirty_region_pipeline(emb_2d_display_t *ptDisplay,
                                              emb_2d_dirty_region_pipeline_t *ptPipeline);

/**
 * @brief  collect visible, drawable widgets that intersect the current dirty region
 * @param  ptDisplay: pointer to the display whose dirty region is active
 */
extern
void emb_2d_display_collect_dirty_widgets(emb_2d_display_t *ptDisplay);

/**
 * @brief  draw the previously collected dirty widgets into a PFB surface
 * @param  ptDisplay: pointer to the display holding the current surface
 */
extern
void emb_2d_display_draw_dirty_widgets(emb_2d_display_t *ptDisplay);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DISPLAY_H */
