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
#include "./core/emb_2d_position.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static inline emb_2d_value_t emb_2d_position_anchor_x(emb_2d_value_t iWidth,
                                                      emb_2d_align_t tAlign);
static inline emb_2d_value_t emb_2d_position_anchor_y(emb_2d_value_t iHeight,
                                                      emb_2d_align_t tAlign);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  align a region's anchor with the corresponding anchor of a reference region
 * @param  ptRegion:    writable region; its size is read and its location
 *                      is overwritten
 * @param  ptReference: reference region in global coordinates
 * @param  tAlign:      alignment modes
 * @param  iOffsetX:    signed x offset applied after alignment; positive is right
 * @param  iOffsetY:    signed y offset applied after alignment; positive is down
 */
void emb_2d_position_align_region(      emb_2d_region_t *ptRegion,
                                  const emb_2d_region_t *ptReference,
                                        emb_2d_align_t   tAlign,
                                        emb_2d_value_t   iOffsetX,
                                        emb_2d_value_t   iOffsetY)
{
    emb_assert(NULL != ptRegion && NULL != ptReference);
    emb_assert(EMB_2D_ALIGN_H_MASK != (tAlign & EMB_2D_ALIGN_H_MASK));
    emb_assert(EMB_2D_ALIGN_V_MASK != (tAlign & EMB_2D_ALIGN_V_MASK));
    emb_assert(0 == (tAlign & ~(EMB_2D_ALIGN_H_MASK | EMB_2D_ALIGN_V_MASK)));

    /* The anchor point of the reference region minus the same anchor point's
       distance from the top-left pixel of the region itself. */
    emb_2d_value_t iX = ptReference->tLocation.iX
                      + emb_2d_position_anchor_x(ptReference->tSize.iWidth,  tAlign)
                      - emb_2d_position_anchor_x(ptRegion->tSize.iWidth,     tAlign)
                      + iOffsetX;
    emb_2d_value_t iY = ptReference->tLocation.iY
                      + emb_2d_position_anchor_y(ptReference->tSize.iHeight, tAlign)
                      - emb_2d_position_anchor_y(ptRegion->tSize.iHeight,    tAlign)
                      + iOffsetY;

    ptRegion->tLocation.iX = iX;
    ptRegion->tLocation.iY = iY;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  compute the horizontal anchor offset from a region's left edge
 * @param  iWidth: width of the region in pixels
 * @param  tAlign: combined alignment; only the horizontal component is used
 * @return distance from the left edge to the selected anchor pixel
 */
static inline emb_2d_value_t emb_2d_position_anchor_x(emb_2d_value_t iWidth,
                                                      emb_2d_align_t tAlign)
{
    emb_2d_value_t iSpan = (iWidth > 0) ? iWidth - 1 : 0;

    /* Left-aligned:   iWidth * 0 >> 1 = 0
       Center-aligned: iWidth * 1 >> 1 = iWidth / 2,
       Right-aligned:  iWidth * 2 >> 1 = iWidth      */
    return (iSpan * (tAlign & EMB_2D_ALIGN_H_MASK)) >> 1;
}

/**
 * @brief  compute the vertical anchor offset from a region's top edge
 * @param  iHeight: height of the region in pixels
 * @param  tAlign:  combined alignment; only the vertical component is used
 * @return distance from the top edge to the selected anchor pixel
 */
static inline emb_2d_value_t emb_2d_position_anchor_y(emb_2d_value_t iHeight,
                                                      emb_2d_align_t tAlign)
{
    emb_2d_value_t iSpan = (iHeight > 0) ? iHeight - 1 : 0;

    /* Top-aligned:    iHeight * 0 >> 3 = 0
       Center-aligned: iHeight * 4 >> 3 = iHeight / 2,
       Bottom-aligned: iHeight * 8 >> 3 = iHeight      */
    return (iSpan * (tAlign & EMB_2D_ALIGN_V_MASK)) >> 3;
}

/*============================ END ===========================================*/
