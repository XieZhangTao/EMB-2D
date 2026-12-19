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

#ifndef EMB_2D_MONITOR_H
#define EMB_2D_MONITOR_H

/*============================ INCLUDES ======================================*/
#include "./render/emb_2d_display.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
// <<< Use Configuration Wizard in Context Menu >>>

// <h> Screen Size

#ifndef EMB_2D_MONITOR0_WIDTH
    // <o> Screen width (pixels) <1-32767>
    // <i> Use a multiple of the horizontal alignment.
    #define EMB_2D_MONITOR0_WIDTH               240
#endif

#ifndef EMB_2D_MONITOR0_HEIGHT
    // <o> Screen height (pixels) <1-32767>
    // <i> Use a multiple of the vertical alignment.
    #define EMB_2D_MONITOR0_HEIGHT              320
#endif

// </h>

// <h> Partial Frame Buffers (PFB)

#ifndef EMB_2D_MONITOR0_PFB_COUNT
    // <o> Number of buffers
    // <i> Use at least one buffer. Two allow drawing into one buffer while
    // <i> the display driver transfers pixels from the other.
    #define EMB_2D_MONITOR0_PFB_COUNT           2
#endif

#ifndef EMB_2D_MONITOR0_PFB_WIDTH
    // <o> Buffer width (pixels) <1-32767>
    // <i> Use a multiple of the horizontal alignment.
    #define EMB_2D_MONITOR0_PFB_WIDTH           240
#endif

#ifndef EMB_2D_MONITOR0_PFB_HEIGHT
    // <o> Buffer height (pixels) <1-32767>
    // <i> Use a multiple of the vertical alignment.
    // <i> Each buffer holds width x height pixels.
    #define EMB_2D_MONITOR0_PFB_HEIGHT          40
#endif

// </h>

// <h> Refresh Region Alignment

#ifndef EMB_2D_MONITOR0_WIDTH_ALIGN_MASK
    // <o> Horizontal alignment
    // <i> Align the starting X coordinate and width of each refresh region.
    // <i> The mask is the alignment in pixels minus one.
    //     <0=> 1 pixel
    //     <1=> 2 pixels
    //     <3=> 4 pixels
    //     <7=> 8 pixels
    #define EMB_2D_MONITOR0_WIDTH_ALIGN_MASK    0
#endif

#ifndef EMB_2D_MONITOR0_HEIGHT_ALIGN_MASK
    // <o> Vertical alignment
    // <i> Align the starting Y coordinate and height of each refresh region.
    // <i> The mask is the alignment in pixels minus one.
    //     <0=> 1 pixel
    //     <1=> 2 pixels
    //     <3=> 4 pixels
    //     <7=> 8 pixels
    #define EMB_2D_MONITOR0_HEIGHT_ALIGN_MASK   0
#endif

// </h>

// <<< end of configuration section >>>

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  Initialize monitor 0 after emb_2d_init().
 * @return The PC display, or NULL if the root widget could not be created.
 */
extern
emb_2d_display_t *emb_2d_monitor0_init(void);

/** Return the PC framebuffer in row-major order. */
extern
emb_2d_color_t *emb_2d_monitor0_get_framebuffer(void);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MONITOR_H */
