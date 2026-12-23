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

#ifndef EMB_2D_TEXT_PRIVATE_H
#define EMB_2D_TEXT_PRIVATE_H

/*============================ INCLUDES ======================================*/
#include "./font/emb_2d_font.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/* Leave room for one signed spacing step and for the glyph rectangle. */
#define EMB_2D_TEXT_COORD_LIMIT (INT32_MAX - INT16_MAX - 2 * UINT8_MAX - 1)

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    int32_t iX;
    int32_t iY;
} emb_2d_text_position_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  add a spacing step, saturating at the coordinate limit
 * @param  iPosition: current pen or baseline coordinate
 * @param  iStep:     signed step in pixels
 * @return the sum, clamped to [-EMB_2D_TEXT_COORD_LIMIT, EMB_2D_TEXT_COORD_LIMIT]
 * @note   The clamp keeps the later addition of a glyph rectangle inside int32_t.
 */
static inline int32_t emb_2d_text_advance_clamped(int32_t iPosition, int32_t iStep)
{
    int32_t iNext = iPosition + iStep;
    /* Casting to uint32_t wraps negative values high, so adding the limit maps
       [-limit, limit] onto [0, 2 * limit]: anything outside that is out of range. */
    if((uint32_t)iNext + EMB_2D_TEXT_COORD_LIMIT > 2U * (uint32_t)EMB_2D_TEXT_COORD_LIMIT)
    {
        return (iNext < 0) ? -EMB_2D_TEXT_COORD_LIMIT : EMB_2D_TEXT_COORD_LIMIT;
    }
    return iNext;
}

/**
 * @brief  place a glyph relative to the pen and the baseline
 * @param  iPenX:     x coordinate of the pen
 * @param  iBaseline: y coordinate of the baseline
 * @param  ptGlyph:   glyph to place
 * @return the top-left corner of the glyph in global coordinates
 * @note   chOffsetY is measured upwards from the baseline, hence the subtraction.
 */
static inline emb_2d_text_position_t emb_2d_text_glyph_position(      int32_t              iPenX,
                                                                      int32_t              iBaseline,
                                                                const emb_2d_font_glyph_t *ptGlyph)
{
    return (emb_2d_text_position_t){
        iPenX + ptGlyph->chOffsetX,
        iBaseline - ptGlyph->chOffsetY,
    };
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_TEXT_PRIVATE_H */
