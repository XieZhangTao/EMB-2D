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
#include "./mask/emb_2d_mask_bitmap.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static void emb_2d_mask_bitmap_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                                emb_2d_value_t             iX,
                                                emb_2d_value_t             iY,
                                                uint16_t                   hwCount,
                                                uint8_t                   *pchCoverage);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  bind a packed bitmap to a generic mask shape
 * @param  ptShape:   non-null shape to initialize
 * @param  ptBitmap:  non-null bitmap that must outlive every use of the shape
 * @param  tLocation: global location of the bitmap's top-left pixel
 * @note   The bitmap data stays read-only: the shape exposes only the row
 *         callback, the per-pixel and span callbacks are left unset.
 */
void emb_2d_mask_bitmap_init(      emb_2d_mask_shape_t  *ptShape,
                             const emb_2d_mask_bitmap_t *ptBitmap,
                                   emb_2d_location_t     tLocation)
{
    emb_assert(NULL != ptShape && NULL != ptBitmap);

    ptShape->tBounds.tLocation  = tLocation;
    ptShape->tBounds.tSize      = ptBitmap->tSize;
    ptShape->fnGetPixelCoverage = NULL;
    ptShape->ptContext          = (void *)ptBitmap;
    ptShape->fnGetRowCoverage   = emb_2d_mask_bitmap_get_row_coverage;
    ptShape->fnGetCandidateSpan = NULL;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  unpack a bitmap row segment into A8 coverage
 * @param  ptShape:     bitmap mask shape
 * @param  iX:          first column of the run, inside tBounds
 * @param  iY:          row of the run, inside tBounds
 * @param  hwCount:     run length, never zero
 * @param  pchCoverage: receives one A8 coverage value per pixel
 * @note   A sample scales to A8 without rounding because 255 divided by the
 *         maximum sample value is an integer for 1, 2, 4 and 8 bpp.
 */
static void emb_2d_mask_bitmap_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                                emb_2d_value_t             iX,
                                                emb_2d_value_t             iY,
                                                uint16_t                   hwCount,
                                                uint8_t                   *pchCoverage)
{
    const emb_2d_mask_bitmap_t *ptBitmap = ptShape->ptContext;
    uint32_t wBitsPerPixel = ptBitmap->chBpp;
    uint32_t wSampleMask   = (1U << wBitsPerPixel) - 1U;
    uint32_t wA8Scale      = 255U / wSampleMask;

    /* Rows are byte aligned, so each row takes ceil(width * bpp / 8) bytes. */
    uint32_t wRowStride = EMB_BITS_TO_BYTES_CEIL((uint32_t)ptBitmap->tSize.iWidth * wBitsPerPixel);

    /* Address the run relative to the bitmap's own top-left corner. */
    const uint8_t *pchRow = ptBitmap->pchData
                          + (uint32_t)(iY - ptShape->tBounds.tLocation.iY) * wRowStride;
    uint32_t wBitOffset = (uint32_t)(iX - ptShape->tBounds.tLocation.iX) * wBitsPerPixel;

    /* Samples are packed MSB first. Each fits in one byte at 1, 2, 4 or 8 bpp.
       wBitOffset >> 3 selects the byte, and wBitOffset & 7 counts bits from
       its left edge; shift past the bits to the right of the sample.

       A2 example: pixel 2 starts at bit offset 4, so shift by 8 - 2 - 4 = 2.

       Pixel index       0    1    2    3
                       +----+----+----+----+
       pchRow[0]       | 11 | 01 | 10 | 00 |
                       +----+----+----+----+
                                   ^^   2 bits to the right
       Shift right 2     00   11   01   10
       & wSampleMask     00   00   00   11
                       -------------------
       wSample           00   00   00   10  = 2
       A8 coverage       2 * (255 / 3) = 170
    */
    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++, wBitOffset += wBitsPerPixel)
    {
        uint32_t wByteIndex = wBitOffset >> 3;
        uint32_t wShift     = 8U - wBitsPerPixel - (wBitOffset & 7U);
        uint32_t wSample    = (pchRow[wByteIndex] >> wShift) & wSampleMask;

        pchCoverage[hwIndex] = (uint8_t)(wSample * wA8Scale);
    }
}

/*============================ END ===========================================*/
