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
#include "./font/emb_2d_font.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  find the glyph of a Unicode code point
 * @param  ptFont: pointer to the font
 * @param  wCode:  the Unicode code point to look up
 * @return pointer to the glyph, or NULL when the font has no glyph for wCode
 * @note   Binary search over the code-sorted table: O(log n) with no allocation.
 */
const emb_2d_font_glyph_t *emb_2d_font_find_glyph(const emb_2d_font_t *ptFont,
                                                        uint32_t       wCode)
{
    uint32_t wLow  = 0;
    uint32_t wHigh = ptFont->wGlyphCount;

    /* First glyph whose code is not below wCode */
    while(wLow < wHigh)
    {
        uint32_t wMiddle = wLow + (wHigh - wLow) / 2U;

        if(ptFont->ptGlyphs[wMiddle].wCode < wCode)
        {
            wLow = wMiddle + 1U;
        }
        else
        {
            wHigh = wMiddle;
        }
    }

    if(wLow == ptFont->wGlyphCount || ptFont->ptGlyphs[wLow].wCode != wCode)
    {
        return NULL;
    }
    return &ptFont->ptGlyphs[wLow];
}

/**
 * @brief  decode the next UTF-8 code point and advance the text pointer
 * @param  ppchText: pointer to the current position in a NUL-terminated string
 * @return decoded value, or 0 at NUL or on a detected decoding error
 * @note   Decoding is permissive and does not perform strict UTF-8 validation.
 *         A lead byte of 0xF8 or higher is consumed. A missing continuation
 *         byte leaves the pointer at the unexpected byte. NUL is never consumed.
 */
uint32_t emb_2d_font_utf8_decode_next(const char **ppchText)
{
    const char *pch = *ppchText;
    uint32_t    wCode = (uint8_t)*pch;

    if(0 == wCode)
    {
        return 0;
    }
    pch++;

    if(wCode >= 0xC0U)
    {
        /* 0xC0..0xDF: 1 continuation byte, 0xE0..0xEF: 2, 0xF0..0xF7: 3.
           A lead byte of 0xF8 or above is above U+10FFFF and stays malformed;
           the mask below would still fold it into a small code, so stop here. */
        if(wCode >= 0xF8U)
        {
            *ppchText = pch;
            return 0;
        }

        uint32_t wTrail = (wCode >= 0xF0U) ? 3U : (wCode >= 0xE0U) ? 2U : 1U;

        wCode &= 0x3FU >> wTrail;
        while(wTrail-- > 0U)
        {
            if(0x80U != ((uint8_t)*pch & 0xC0U))
            {
                /* Truncated: report the error and resume at the bad byte */
                *ppchText = pch;
                return 0;
            }
            wCode = (wCode << 6) | ((uint8_t)*pch++ & 0x3FU);
        }
    }

    *ppchText = pch;
    return wCode;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
