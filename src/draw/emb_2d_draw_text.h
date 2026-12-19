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

typedef struct {
    emb_2d_size_t   tSize;
    emb_2d_region_t tBounds;
    emb_2d_value_t  iGlyphTop;    /*!< relative to the baseline */
    emb_2d_value_t  iGlyphBottom; /*!< relative to the baseline, exclusive */
} emb_2d_text_metrics_t;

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

/**
 * @brief  measure a UTF-8 text block and its glyph bounds
 * @param  ptFont:        pointer to the font
 * @param  pchText:       NUL-terminated UTF-8 string; '\n' starts a new line
 * @param  chLetterSpace: pixels added after every glyph
 * @param  chLineSpace:   pixels added between lines
 * @return all-zero metrics for a NULL font, a NULL string, or an empty string
 * @note   tSize is the advance of the last glyph along each axis, so trailing
 *         letter spacing is not included. tBounds spans both the glyph ink and
 *         the layout box. iGlyphTop and iGlyphBottom are offsets from the
 *         baseline and keep the INT16_MAX / INT16_MIN sentinels when the text
 *         has no glyph with ink.
 */
extern
emb_2d_text_metrics_t emb_2d_text_measure(const emb_2d_font_t *ptFont,
                                          const char          *pchText,
                                          uint8_t              chLetterSpace,
                                          uint8_t              chLineSpace);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_DRAW_TEXT_H */
