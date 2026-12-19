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
#include "./mask/emb_2d_mask_bitmap.h"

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
static inline int32_t emb_2d_text_advance(int32_t iPosition, int32_t iStep);
static inline emb_2d_text_position_t emb_2d_text_glyph_position(      int32_t                    iPenX,
                                                                      int32_t                    iBaseline,
                                                                const emb_2d_font_glyph_t       *ptGlyph);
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
    emb_assert(NULL != ptSurface && NULL != ptFont && NULL != pchText && NULL != ptDsc);
    if(0 == ptDsc->chOpacity)
    {
        return;
    }

    emb_2d_value_t iGlyphTop    = ptDsc->iGlyphTop;
    emb_2d_value_t iGlyphBottom = ptDsc->iGlyphBottom;
    if(iGlyphTop >= iGlyphBottom)
    {
        /* Bounds for any glyph representable by the font format. */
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
        bool bBelow = (iBaseline + iGlyphTop >= iClipBottom);
        if(bAbove || bBelow)
        {
            if((bAbove && iLineStep <= 0) || (bBelow && iLineStep >= 0))
            {
                break;
            }
            /* Find the next line without searching the glyph table. */
            pchText = emb_2d_text_skip_line(pchText);
            iBaseline = emb_2d_text_advance(iBaseline, iLineStep);
            continue;
        }

        int32_t iPenX = tLocation.iX;
        while('\0' != *pchText)
        {
            uint32_t wCode = emb_2d_font_utf8_decode(&pchText);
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
            if(    ptGlyph->chWidth > 0 && ptGlyph->chHeight > 0
                && tGlyph.iX < iClipRight  && tGlyph.iX + ptGlyph->chWidth  > iClipLeft
                && tGlyph.iY < iClipBottom && tGlyph.iY + ptGlyph->chHeight > iClipTop)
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

            iPenX = emb_2d_text_advance(iPenX, (int32_t)ptDsc->iLetterSpace + ptGlyph->chAdvance);
        }
        iBaseline = emb_2d_text_advance(iBaseline, iLineStep);
    }
}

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
        uint32_t wCode = emb_2d_font_utf8_decode(&pchText);
        if('\n' == wCode)
        {
            iPenX = 0;
            iBaseline = emb_2d_text_advance(iBaseline, iLineStep);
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
        iPenX = emb_2d_text_advance(iPenX, ptGlyph->chAdvance + chLetterSpace);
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
/**
 * @brief  add a spacing step, saturating at the coordinate limit
 * @param  iPosition: current pen or baseline coordinate
 * @param  iStep:     signed step in pixels
 * @return the sum, clamped to [-EMB_2D_TEXT_COORD_LIMIT, EMB_2D_TEXT_COORD_LIMIT]
 * @note   The clamp keeps the later addition of a glyph rectangle inside int32_t.
 */
static inline int32_t emb_2d_text_advance(int32_t iPosition, int32_t iStep)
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
static inline emb_2d_text_position_t emb_2d_text_glyph_position(int32_t                    iPenX,
                                                                int32_t                    iBaseline,
                                                                const emb_2d_font_glyph_t *ptGlyph)
{
    return (emb_2d_text_position_t){
        iPenX + ptGlyph->chOffsetX,
        iBaseline - ptGlyph->chOffsetY,
    };
}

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
                       ? (uint8_t)*pchText++ : emb_2d_font_utf8_decode(&pchText);
        if('\n' == wCode)
        {
            break;
        }
    }
    return pchText;
}

/*============================ END ===========================================*/
