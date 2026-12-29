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
    const emb_2d_font_glyph_t *ptGlyphs = ptFont->ptGlyphs;
    uint32_t wLow  = 0;
    uint32_t wHigh = ptFont->wGlyphCount;

    while(wLow < wHigh)
    {
        uint32_t wMiddle = wLow + (wHigh - wLow) / 2U;
        uint32_t wFound  = ptGlyphs[wMiddle].wCode;

        if(wFound < wCode)
        {
            wLow = wMiddle + 1U;
        }
        else if(wFound > wCode)
        {
            wHigh = wMiddle;
        }
        else
        {
            return &ptGlyphs[wMiddle];
        }
    }

    return NULL;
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
    const uint8_t *pch    = (const uint8_t *)*ppchText;
    uint8_t        chLead = *pch;
    uint32_t       wCode;
    uint32_t       wTrail;

    /* NUL terminates the string and is never consumed. */
    if(0U == chLead)
    {
        return 0U;
    }

    if(chLead < 0x80U)
    {
        *ppchText += 1;
        return chLead;
    }
    else if(chLead < 0xC0U)         /* stray continuation byte: pass through */
    {
        wCode  = chLead;
        wTrail = 0U;
    }
    else if(chLead < 0xE0U)         /* 0xC0..0xDF: 2-byte sequence           */
    {
        wCode  = chLead & 0x1FU;
        wTrail = 1U;
    }
    else if(chLead < 0xF0U)         /* 0xE0..0xEF: 3-byte sequence           */
    {
        wCode  = chLead & 0x0FU;
        wTrail = 2U;
    }
    else if(chLead < 0xF8U)         /* 0xF0..0xF7: 4-byte sequence           */
    {
        wCode  = chLead & 0x07U;
        wTrail = 3U;
    }
    else                            /* 0xF8..0xFF: above U+10FFFF, malformed */
    {
        *ppchText += 1;
        return 0U;
    }

    pch++;
    for(uint32_t wIndex = 0U; wIndex < wTrail; wIndex++)
    {
        if(0x80U != (pch[wIndex] & 0xC0U))
        {
            /* Truncated: report the error and resume at the bad byte */
            *ppchText = (const char *)(pch + wIndex);
            return 0U;
        }
        wCode = (wCode << 6) | (pch[wIndex] & 0x3FU);
    }

    *ppchText = (const char *)(pch + wTrail);
    return wCode;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
