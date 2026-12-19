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
 * @brief  decode one UTF-8 character and advance the pointer past it
 * @param  ppchText: in: the text; out: the character after the decoded one
 * @return the Unicode code point, or 0 for a malformed sequence
 * @note   A malformed byte is consumed on its own, so a bad sequence produces
 *         one 0 and decoding resumes at the next byte. This keeps a truncated
 *         string from stalling the text renderer.
 * @note   A NUL byte decodes to 0 and is left for the caller to detect: the
 *         pointer is not advanced past it.
 */
uint32_t emb_2d_font_utf8_decode(const char **ppchText)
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
