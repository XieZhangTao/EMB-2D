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

/*============================ INCLUDES ======================================*/
#include "./font/emb_2d_text_metrics.h"
#include "./font/emb_2d_text_private.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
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
emb_2d_text_metrics_t emb_2d_text_measure(const emb_2d_font_t *ptFont,
                                          const char          *pchText,
                                          uint8_t              chLetterSpace,
                                          uint8_t              chLineSpace)
{
    emb_2d_text_metrics_t tMetrics = {0};
    if(NULL == ptFont || NULL == pchText || '\0' == *pchText)
    {
        return tMetrics;
    }

    int32_t  iPenX     = 0;
    int32_t  iBaseline = ptFont->chBaseline;
    emb_2d_value_t iLineStep = ptFont->chLineHeight + chLineSpace;
    int32_t  iWidth  = 0;
    int32_t  iLeft   = 0, iTop = 0, iRight = 0, iBottom = 0;
    tMetrics.iGlyphTop    = INT16_MAX;
    tMetrics.iGlyphBottom = INT16_MIN;

    while('\0' != *pchText)
    {
        uint32_t wCode = emb_2d_font_utf8_decode_next(&pchText);
        if('\n' == wCode)
        {
            iPenX = 0;
            iBaseline = emb_2d_text_advance_clamped(iBaseline, iLineStep);
            continue;
        }

        const emb_2d_font_glyph_t *ptGlyph = emb_2d_font_find_glyph(ptFont, wCode);
        if(NULL == ptGlyph)
        {
            continue;
        }
        if(ptGlyph->chWidth > 0 && ptGlyph->chHeight > 0)
        {
            emb_2d_text_position_t tGlyph = emb_2d_text_glyph_position(iPenX, iBaseline, ptGlyph);
            iLeft   = MIN(iLeft, tGlyph.iX);
            iTop    = MIN(iTop, tGlyph.iY);
            iRight  = MAX(iRight, tGlyph.iX + ptGlyph->chWidth);
            iBottom = MAX(iBottom, tGlyph.iY + ptGlyph->chHeight);
            emb_2d_value_t iGlyphTop = -ptGlyph->chOffsetY;
            tMetrics.iGlyphTop = MIN(tMetrics.iGlyphTop, iGlyphTop);
            tMetrics.iGlyphBottom
                = (emb_2d_value_t)MAX(tMetrics.iGlyphBottom, iGlyphTop + ptGlyph->chHeight);
        }

        /* Letter spacing only contributes to the width once another glyph follows. */
        iWidth = MAX(iWidth, iPenX + ptGlyph->chAdvance);
        iPenX = emb_2d_text_advance_clamped(iPenX, ptGlyph->chAdvance + chLetterSpace);
    }

    /* The baseline travel so far plus one last line of glyphs. */
    int32_t iHeight = iBaseline - ptFont->chBaseline + ptFont->chLineHeight;
    tMetrics.tSize = (emb_2d_size_t){
        (emb_2d_value_t)MIN(iWidth, INT16_MAX),
        (emb_2d_value_t)MIN(iHeight, INT16_MAX),
    };
    tMetrics.tBounds.tLocation = (emb_2d_location_t){
        (emb_2d_value_t)iLeft, (emb_2d_value_t)iTop
    };
    /* The box covers the glyph ink and the layout box, whichever reaches further. */
    tMetrics.tBounds.tSize = (emb_2d_size_t){
        (emb_2d_value_t)MIN(MAX(iRight, iWidth) - iLeft, INT16_MAX),
        (emb_2d_value_t)MIN(MAX(iBottom, iHeight) - iTop, INT16_MAX),
    };
    return tMetrics;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
