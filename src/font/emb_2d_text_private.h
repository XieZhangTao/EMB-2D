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
