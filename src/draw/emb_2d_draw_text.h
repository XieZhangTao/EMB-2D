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

#ifndef EMB_2D_DRAW_TEXT_H
#define EMB_2D_DRAW_TEXT_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_surface.h"
#include "./font/emb_2d_font.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_color_t tColor;
    int16_t        iLetterSpace;
    int16_t        iLineSpace;
    emb_2d_value_t iGlyphTop;    /*!< optional minimum glyph top relative to the baseline */
    emb_2d_value_t iGlyphBottom; /*!< optional maximum glyph bottom relative to the baseline, exclusive */
    uint8_t        chOpacity;
} emb_2d_draw_text_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  draw anti-aliased UTF-8 text into one surface
 * @param  ptSurface:  pointer to the surface
 * @param  ptFont:     pointer to the font
 * @param  pchText:    NUL-terminated UTF-8 string; '\n' starts a new line
 * @param  tLocation:  global location of the top-left corner of the first line
 * @param  ptDsc:      color, opacity and spacing
 * @note   Characters without a glyph are skipped. Only glyphs intersecting the
 *         surface perform pixel work.
 */
extern
void emb_2d_draw_text(      emb_2d_surface_t       *ptSurface,
                      const emb_2d_font_t          *ptFont,
                      const char                   *pchText,
                            emb_2d_location_t       tLocation,
                      const emb_2d_draw_text_dsc_t *ptDsc);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_TEXT_H */
