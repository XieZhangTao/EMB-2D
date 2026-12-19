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

#ifndef EMB_2D_FONT_H
#define EMB_2D_FONT_H

/*============================ INCLUDES ======================================*/
#include <stddef.h>
#include <stdint.h>

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/**
 * @brief  declare a font defined in another translation unit
 * @param  name: identifier of the emb_2d_font_t instance
 * @note   Generated fonts come without a header; write this where the font is
 *         used
 */
#define EMB_2D_FONT_DECLARE(name)   extern const emb_2d_font_t name;

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/**
 * @brief  one glyph of a font
 * @note   The glyph bitmap is chWidth x chHeight pixels at the font's bpp. Its
 *         top-left pixel is drawn at (pen x + chOffsetX, baseline y - chOffsetY),
 *         so chOffsetY is the height of the glyph's top above the baseline.
 *         A glyph without ink (a space) has chWidth == 0.
 */
typedef struct {
    uint32_t wCode;         /*!< Unicode code point */
    uint32_t wOffset;       /*!< byte offset of the bitmap in emb_2d_font_t::pchBitmaps */
    uint8_t  chWidth;
    uint8_t  chHeight;
    int8_t   chOffsetX;
    int8_t   chOffsetY;
    uint8_t  chAdvance;     /*!< pen advance in pixels */
} emb_2d_font_glyph_t;

/**
 * @brief  a font: a code-sorted glyph table plus the bitmaps it indexes
 * @note   A generated font (see tools/emb2dgen) is a plain const instance of
 *         this struct, so a font lives in ROM and needs no initialization.
 */
typedef struct {
    const emb_2d_font_glyph_t *ptGlyphs;    /*!< sorted by wCode, ascending */
    uint32_t                   wGlyphCount;
    const uint8_t             *pchBitmaps;
    uint8_t                    chBpp;       /*!< 1, 2, 4 or 8, see emb_2d_mask_bitmap_t */
    uint8_t                    chLineHeight;
    uint8_t                    chBaseline;  /*!< from the top of a line to the baseline */
} emb_2d_font_t;
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  find the glyph of a Unicode code point
 * @param  ptFont: pointer to the font
 * @param  wCode:  the Unicode code point to look up
 * @return pointer to the glyph, or NULL when the font has no glyph for wCode
 * @note   Binary search over the code-sorted table: O(log n) with no allocation.
 */
extern
const emb_2d_font_glyph_t *emb_2d_font_find_glyph(const emb_2d_font_t *ptFont,
                                                        uint32_t       wCode);

/**
 * @brief  decode one UTF-8 character and advance the pointer past it
 * @param  ppchText: in: the text; out: the character after the decoded one
 * @return the Unicode code point, or 0 for a malformed sequence
 * @note   A malformed byte is consumed on its own, so a bad sequence produces
 *         one 0 and decoding resumes at the next byte. This keeps a truncated
 *         string from stalling the text renderer.
 * @note   A NUL byte decodes to 0 and is left for the caller to detect: the
 *         pointer is not advanced past it.
 */
extern
uint32_t emb_2d_font_utf8_decode(const char **ppchText);
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_FONT_H */
