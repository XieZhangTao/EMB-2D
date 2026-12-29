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
#include "./draw/emb_2d_draw_text.h"
#include "./draw/emb_2d_draw_mask.h"
#include "./font/emb_2d_text_metrics.h"
#include "./font/emb_2d_text_private.h"
#include "./mask/emb_2d_mask_bitmap.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static const char *emb_2d_text_skip_line(const char *pchText);

/*============================ IMPLEMENTATION ================================*/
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
void emb_2d_draw_text(      emb_2d_surface_t            *ptSurface,
                      const emb_2d_font_t               *ptFont,
                      const char                        *pchText,
                            emb_2d_location_t            tLocation,
                      const emb_2d_draw_text_dsc_t      *ptDsc)
{
    emb_assert(    NULL != ptSurface 
                && NULL != ptFont 
                && NULL != pchText 
                && NULL != ptDsc);

    if(0 == ptDsc->chOpacity)
    {
        return;
    }

    emb_2d_value_t iGlyphTop    = ptDsc->iGlyphTop;
    emb_2d_value_t iGlyphBottom = ptDsc->iGlyphBottom;

    /* If no valid glyph bounds are provided, use the default vertical bounds
       that cover every glyph representable by the font format. */
    if(iGlyphTop >= iGlyphBottom)
    {
        iGlyphTop    = -INT8_MAX;
        iGlyphBottom = -INT8_MIN + UINT8_MAX;
    }

    int32_t  iBaseline    = (int32_t)tLocation.iY + ptFont->chBaseline;
    int32_t  iLineStep    = (int32_t)ptDsc->iLineSpace + ptFont->chLineHeight;
    emb_2d_value_t iClipTop    = ptSurface->tBounds.tLocation.iY;
    emb_2d_value_t iClipBottom = iClipTop + ptSurface->tBounds.tSize.iHeight;
    emb_2d_value_t iClipLeft   = ptSurface->tBounds.tLocation.iX;
    emb_2d_value_t iClipRight  = iClipLeft + ptSurface->tBounds.tSize.iWidth;

    bool bAdvanceRight = (ptDsc->iLetterSpace >= 0);
    while('\0' != *pchText)
    {
        bool bAbove = (iBaseline + iGlyphBottom <= iClipTop);
        bool bBelow = (iBaseline + iGlyphTop    >= iClipBottom);
        
        /* Stop drawing if this line and all remaining lines are outside the clip. */
        if((bAbove && iLineStep <= 0) || (bBelow && iLineStep >= 0))
        {
            break;
        }

        /* Skip this line if it is outside the clip and later lines may be visible. */
        if(bAbove || bBelow)
        {
            pchText   = emb_2d_text_skip_line(pchText);
            iBaseline = iBaseline + iLineStep;
            continue;
        }

        int32_t iPenX = tLocation.iX;
        while('\0' != *pchText)
        {
            uint32_t wCode = emb_2d_font_utf8_decode_next(&pchText);
            if('\n' == wCode)
            {
                break;
            }

            const emb_2d_font_glyph_t *ptGlyph = emb_2d_font_find_glyph(ptFont, wCode);
            if(NULL == ptGlyph)
            {
                continue;
            }

            emb_2d_text_position_t tGlyph = emb_2d_text_glyph_position(iPenX, iBaseline, ptGlyph);
            if(    ptGlyph->chWidth > 0
                && ptGlyph->chHeight > 0
                && tGlyph.iX < iClipRight
                && tGlyph.iX + ptGlyph->chWidth  > iClipLeft
                && tGlyph.iY < iClipBottom
                && tGlyph.iY + ptGlyph->chHeight > iClipTop)
            {
                emb_2d_mask_bitmap_t tBitmap = {
                    .pchData = ptFont->pchBitmaps + ptGlyph->wOffset,
                    .tSize   = {ptGlyph->chWidth, ptGlyph->chHeight},
                    .chBpp   = ptFont->chBpp,
                };
                emb_2d_location_t tGlyphLocation = {
                    (emb_2d_value_t)tGlyph.iX, (emb_2d_value_t)tGlyph.iY
                };
                emb_2d_mask_shape_t tMask;

                emb_2d_mask_bitmap_init(&tMask, &tBitmap, tGlyphLocation);
                emb_2d_draw_mask(ptSurface, &tMask, ptDsc->tColor, ptDsc->chOpacity);
            }
            else if(bAdvanceRight && iPenX >= iClipRight - INT8_MIN)
            {
                /* Even the most negative glyph offset cannot reach the clip. */
                pchText = emb_2d_text_skip_line(pchText);
                break;
            }

            iPenX += (int32_t)ptDsc->iLetterSpace + ptGlyph->chAdvance;
        }
        iBaseline += iLineStep;
    }
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  move to the start of the next line
 * @param  pchText: text standing anywhere in the current line
 * @return the character after the next '\n', or the terminating NUL
 * @note   Walks the UTF-8 text without looking glyphs up: a multi-byte character
 *         is decoded only to know how far to step over it.
 */
static const char *emb_2d_text_skip_line(const char *pchText)
{
    while('\0' != *pchText)
    {
        uint32_t wCode = ((uint8_t)*pchText < 0x80U)
                       ? (uint8_t)*pchText++ : emb_2d_font_utf8_decode_next(&pchText);
        if('\n' == wCode)
        {
            break;
        }
    }
    return pchText;
}

/*============================ END ===========================================*/
