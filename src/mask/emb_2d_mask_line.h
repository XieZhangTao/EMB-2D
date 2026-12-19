/****************************************************************************
*  Copyright 2025 xzt (Email:genuine2001@163.com)                           *
*                                                                           *
*  Licensed under the Apache License, Version 2.0 (the "License");          *
*  you may not use this file except in compliance with the License.         *
*  You may obtain a copy of the License at                                  *
*                                                                           *
*     http://www.apache.org/licenses/LICENSE-2.0                            *
*                                                                           *
*  Unless required by applicable law or agreed to in writing, software      *
*  distributed under the License is distributed on an "AS IS" BASIS,        *
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. *
*  See the License for the specific language governing permissions and      *
*  limitations under the License.                                           *
*                                                                           *
****************************************************************************/

#ifndef EMB_2D_MASK_LINE_H
#define EMB_2D_MASK_LINE_H

/*============================ INCLUDES ======================================*/
#include "./mask/emb_2d_mask.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/* Stroke radii (halfWidth + 4, in 1/8 px) above this are not row-restricted:
   the span calculations would not stay inside int32_t. This permits widths
   up to 1023 pixels. */
#ifndef EMB_2D_MASK_LINE_SPAN_MAX_REACH
#   define EMB_2D_MASK_LINE_SPAN_MAX_REACH           4096
#endif
/* The span callback is only enabled when the bounding box is at least
   4 * width + this many pixels wide; below that there is little to skip. */
#ifndef EMB_2D_MASK_LINE_SPAN_MIN_EXTRA
#   define EMB_2D_MASK_LINE_SPAN_MIN_EXTRA           16
#endif
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    int32_t iX0, iY0;           /*!< first endpoint, 1/8 px */
    int32_t iEndX, iEndY;       /*!< second endpoint relative to the first, 1/8 px */
    int32_t wLength;            /*!< segment length, 1/8 px */
    int32_t wUnitX, wUnitY;     /*!< direction from the first to the second, Q14 */
    int32_t wHalfWidth;         /*!< half of the stroke width, 1/8 px */
} emb_2d_mask_line_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  bind a line segment to a generic mask shape
 * @param  ptShape: non-null shape to initialize
 * @param  ptLine:  non-null line storage, outliving every use of the shape
 * @param  tStart:  first endpoint in global coordinates
 * @param  tEnd:    second endpoint in global coordinates
 * @param  iWidth:  stroke width in pixels; values below 1 use 1
 * @note   Each endpoint delta must fit within 2048 pixels on both axes.
 *         Coverage ramps linearly over one pixel at the stroke edge and across
 *         the round caps. Only the row callback is always set; the span
 *         callback is enabled when it can skip enough of a row safely.
 */
extern
void emb_2d_mask_line_init(emb_2d_mask_shape_t *ptShape,
                           emb_2d_mask_line_t  *ptLine,
                           emb_2d_location_t    tStart,
                           emb_2d_location_t    tEnd,
                           emb_2d_value_t       iWidth);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MASK_LINE_H */
