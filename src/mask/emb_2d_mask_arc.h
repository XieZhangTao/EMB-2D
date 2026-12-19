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

#ifndef EMB_2D_MASK_ARC_H
#define EMB_2D_MASK_ARC_H

/*============================ INCLUDES ======================================*/
#include "./mask/emb_2d_mask.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    int32_t iCenterX, iCenterY;     /*!< centre, 1/8 px */
    int32_t wRadius;                /*!< mid-stroke radius, 1/8 px */
    int32_t wHalfWidth;             /*!< half of the stroke width, 1/8 px */
    int32_t wCutX0, wCutY0;         /*!< direction of the first cut, Q14 */
    int32_t wCutX1, wCutY1;         /*!< direction of the second cut, Q14 */
    int32_t iCutSign;               /*!< +1 for a sweep of 180 degrees or less, else -1 */
    int32_t iInnerLimit;            /*!< squared distance below which the pixel is empty */
    int32_t iOuterLimit;            /*!< squared distance above which the pixel is empty */
    uint8_t bClosed;                /*!< 1 for a full circle, the cuts are ignored */
    /* Cache of the last row's column ranges. A row is asked for in chunks, and
       working the ranges out again per chunk would cost more than the pixels. */
    emb_2d_value_t iCachedRow;      /*!< row the fields below were worked out for */
    emb_2d_value_t iCachedFrom;     /*!< first covered column of that row */
    emb_2d_value_t iCachedTo;       /*!< end (exclusive) of the covered columns */
    emb_2d_value_t iCachedHoleFrom; /*!< first column of the hole */
    emb_2d_value_t iCachedHoleTo;   /*!< end (exclusive) of the hole */
    uint8_t bCachedEmpty;           /*!< 1 if that row has no covered column */
} emb_2d_mask_arc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  bind an annular arc to a generic mask shape
 * @param  ptShape:      non-null shape to initialize
 * @param  ptArc:        non-null arc storage, outliving every use of the shape
 * @param  tCenter:      arc center in global coordinates
 * @param  iRadius:      mid-stroke radius in pixels; values below 1 use 1
 * @param  iStartAngle:  first cut angle in degrees; 0 is +x, angles grow +y
 * @param  iSweep:       swept angle in degrees; 0 after normalization is a full
 *                       ring
 * @param  iWidth:       stroke width in pixels; values below 1 use 1
 * @note   Coverage ramps linearly over one pixel at the radial and angular
 *         edges. Only the row and span callbacks are set.
 */
extern
void emb_2d_mask_arc_init(emb_2d_mask_shape_t *ptShape,
                          emb_2d_mask_arc_t   *ptArc,
                          emb_2d_location_t    tCenter,
                          emb_2d_value_t       iRadius,
                          emb_2d_value_t       iStartAngle,
                          emb_2d_value_t       iSweep,
                          emb_2d_value_t       iWidth);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MASK_ARC_H */
