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
#include "./draw/emb_2d_draw_image.h"
#include "./mask/emb_2d_mask_bitmap.h"
#include "./draw/emb_2d_draw_mask.h"
#include "./core/emb_2d_blend.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
#if EMB_2D_COLOR_FORMAT == 16
static inline emb_2d_color_t emb_2d_image_rgb888_to_rgb565(const uint8_t *pchSrc);
static inline emb_2d_color_t emb_2d_image_argb8888_to_rgb565(uint32_t wArgb);
static inline uint8_t emb_2d_image_mask_alpha(uint8_t chCoverage, uint8_t chOpacity);
static inline uint32_t emb_2d_image_prepare_palette_entry(uint32_t wArgb, uint8_t chOpacity);
#endif

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  draw an image of any format into one surface
 * @param  ptSurface:  pointer to the surface
 * @param  ptImage:    pointer to the image
 * @param  tLocation:  global location of the image's top-left pixel
 * @param  ptDsc:      color, opacity and optional mask
 * @note   A1..A8 images are coverage masks: they are painted in ptDsc->tColor,
 *         and the gray levels are their anti-aliased edge.
 *         RGB565, RGB565_KEY, RGB888, ARGB8888 and indexed images carry their
 *         own colors. RGB565_KEY skips pixels equal to the key. ARGB8888 and
 *         indexed images use the alpha of the pixel or palette entry.
 *         If ptDsc->ptMask is set (an A1..A8 image placed at
 *         the same top-left), it scales the coverage of a colour image: a pixel
 *         outside the mask is not drawn. It is ignored for A1..A8 images.
 *         Colour images need EMB_2D_COLOR_FORMAT == 16 and are not drawn
 *         otherwise. An RGB565 image with opacity 255 and no mask is copied
 *         row by row.
 */
void emb_2d_draw_image(      emb_2d_surface_t        *ptSurface,
                       const emb_2d_image_dsc_t      *ptImage,
                             emb_2d_location_t        tLocation,
                       const emb_2d_draw_image_dsc_t *ptDsc)
{
    emb_assert(NULL != ptSurface && NULL != ptImage && NULL != ptDsc);

    emb_2d_mask_bitmap_t tBitmap;
    emb_2d_mask_shape_t  tMask;

    if(ptImage->chFormat <= EMB_2D_IMAGE_A8)
    {
        tBitmap.pchData = ptImage->pvData;
        tBitmap.tSize   = ptImage->tSize;
        tBitmap.chBpp   = (uint8_t)ptImage->chFormat;
        emb_2d_mask_bitmap_init(&tMask, &tBitmap, tLocation);
        emb_2d_draw_mask(ptSurface, &tMask, ptDsc->tColor, ptDsc->chOpacity);
        return;
    }

#if EMB_2D_COLOR_FORMAT == 16
    emb_2d_region_t tImageRegion = {
        .tLocation = tLocation,
        .tSize     = ptImage->tSize,
    };
    emb_2d_region_t tClip;
    if(!emb_2d_region_intersect(&tImageRegion, &ptSurface->tBounds, &tClip))
    {
        return;
    }

    emb_2d_value_t iSurfaceX = ptSurface->tBounds.tLocation.iX;
    emb_2d_value_t iLeft     = tClip.tLocation.iX;
    emb_2d_value_t iTop      = tClip.tLocation.iY;
    emb_2d_value_t iRight    = iLeft + tClip.tSize.iWidth;
    emb_2d_value_t iBottom   = iTop + tClip.tSize.iHeight;
    emb_2d_value_t iWidth    = ptImage->tSize.iWidth;
    emb_2d_value_t iWidth0   = tClip.tSize.iWidth;

    uint8_t chCoverage[EMB_2D_DRAW_CHUNK];
    uint8_t chOpacity = ptDsc->chOpacity;

    if(NULL != ptDsc->ptMask)
    {
        emb_assert(ptDsc->ptMask->chFormat <= EMB_2D_IMAGE_A8);

        tBitmap.pchData = ptDsc->ptMask->pvData;
        tBitmap.tSize   = ptDsc->ptMask->tSize;
        tBitmap.chBpp   = (uint8_t)ptDsc->ptMask->chFormat;
        emb_2d_mask_bitmap_init(&tMask, &tBitmap, tLocation);
    }

    /* The format switch is outside every loop: the format never changes, so
       keeping it inside the pixel loop prevents the compiler from simplifying
       the body and adds a branch per pixel. Each case has its own typed source
       pointer, removing the per-pixel * wBytes multiplication. */
    switch(ptImage->chFormat)
    {
    case EMB_2D_IMAGE_RGB565:
        for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
        {
            const uint16_t *pwSrc = (const uint16_t *)ptImage->pvData
                                  + (uint32_t)(iY - tLocation.iY) * (uint32_t)iWidth
                                  + (uint32_t)(iLeft - tLocation.iX);
            emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY)
                                  + (iLeft - iSurfaceX);

            if(NULL == ptDsc->ptMask)
            {
                if(255 == chOpacity)
                {
                    memcpy(ptRow, pwSrc, (size_t)iWidth0 * 2U);
                    continue;
                }
                for(emb_2d_value_t i = 0; i < iWidth0; i++)
                {
                    emb_2d_rgb_blend_pixel(&ptRow[i], pwSrc[i], chOpacity);
                }
            }
            else
            {
                for(emb_2d_value_t iX = iLeft; iX < iRight; iX += EMB_2D_DRAW_CHUNK)
                {
                    uint16_t hwN = (uint16_t)MIN(iRight - iX, EMB_2D_DRAW_CHUNK);
                    emb_2d_value_t iOff = iX - iLeft;
                    emb_2d_mask_shape_get_row_coverage(&tMask, iX, iY, hwN, chCoverage);
                    for(uint16_t hwIndex = 0; hwIndex < hwN; hwIndex++)
                    {
                        emb_2d_rgb_blend_pixel(&ptRow[iOff + hwIndex],
                                               pwSrc[iOff + hwIndex],
                                               emb_2d_image_mask_alpha(chCoverage[hwIndex], chOpacity));
                    }
                }
            }
        }
        break;

    case EMB_2D_IMAGE_RGB565_KEY:
    {
        emb_2d_color_t tKey = (emb_2d_color_t)ptImage->wColorKey;
        for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
        {
            const uint16_t *pwSrc = (const uint16_t *)ptImage->pvData
                                  + (uint32_t)(iY - tLocation.iY) * (uint32_t)iWidth
                                  + (uint32_t)(iLeft - tLocation.iX);
            emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY)
                                  + (iLeft - iSurfaceX);

            if(NULL == ptDsc->ptMask)
            {
                for(emb_2d_value_t i = 0; i < iWidth0; i++)
                {
                    if(pwSrc[i] != tKey)
                    {
                        emb_2d_rgb_blend_pixel(&ptRow[i], pwSrc[i], chOpacity);
                    }
                }
            }
            else
            {
                for(emb_2d_value_t iX = iLeft; iX < iRight; iX += EMB_2D_DRAW_CHUNK)
                {
                    uint16_t hwN = (uint16_t)MIN(iRight - iX, EMB_2D_DRAW_CHUNK);
                    emb_2d_value_t iOff = iX - iLeft;
                    emb_2d_mask_shape_get_row_coverage(&tMask, iX, iY, hwN, chCoverage);
                    for(uint16_t hwIndex = 0; hwIndex < hwN; hwIndex++)
                    {
                        if(pwSrc[iOff + hwIndex] == tKey)
                        {
                            continue;
                        }
                        emb_2d_rgb_blend_pixel(&ptRow[iOff + hwIndex],
                                               pwSrc[iOff + hwIndex],
                                               emb_2d_image_mask_alpha(chCoverage[hwIndex], chOpacity));
                    }
                }
            }
        }
        break;
    }

    case EMB_2D_IMAGE_RGB888:
        for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
        {
            const uint8_t *pchSrc = (const uint8_t *)ptImage->pvData
                                  + ((uint32_t)(iY - tLocation.iY) * (uint32_t)iWidth
                                  + (uint32_t)(iLeft - tLocation.iX)) * 3U;
            emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY)
                                  + (iLeft - iSurfaceX);

            if(NULL == ptDsc->ptMask)
            {
                for(emb_2d_value_t i = 0; i < iWidth0; i++, pchSrc += 3)
                {
                    emb_2d_rgb_blend_pixel(&ptRow[i],
                                           emb_2d_image_rgb888_to_rgb565(pchSrc),
                                           chOpacity);
                }
            }
            else
            {
                for(emb_2d_value_t iX = iLeft; iX < iRight; iX += EMB_2D_DRAW_CHUNK)
                {
                    uint16_t hwN = (uint16_t)MIN(iRight - iX, EMB_2D_DRAW_CHUNK);
                    emb_2d_value_t iOff = iX - iLeft;
                    emb_2d_mask_shape_get_row_coverage(&tMask, iX, iY, hwN, chCoverage);
                    for(uint16_t hwIndex = 0; hwIndex < hwN; hwIndex++, pchSrc += 3)
                    {
                        emb_2d_rgb_blend_pixel(&ptRow[iOff + hwIndex],
                                               emb_2d_image_rgb888_to_rgb565(pchSrc),
                                               emb_2d_image_mask_alpha(chCoverage[hwIndex], chOpacity));
                    }
                }
            }
        }
        break;

    case EMB_2D_IMAGE_ARGB8888:
        for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
        {
            const uint32_t *pwSrc = (const uint32_t *)ptImage->pvData
                                  + (uint32_t)(iY - tLocation.iY) * (uint32_t)iWidth
                                  + (uint32_t)(iLeft - tLocation.iX);
            emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY)
                                  + (iLeft - iSurfaceX);

            if(NULL == ptDsc->ptMask)
            {
                emb_2d_color_t *ptEnd = ptRow + iWidth0;
                while(ptRow != ptEnd)
                {
                    uint32_t wArgb = *pwSrc++;
                    /* when opacity is 255 the pixel alpha is used as-is: no mul */
                    uint8_t chAlpha = (255U == chOpacity)
                                    ? (uint8_t)(wArgb >> 24)
                                    : emb_2d_alpha_mul((uint8_t)(wArgb >> 24), chOpacity);
                    emb_2d_rgb_blend_pixel(ptRow++, emb_2d_image_argb8888_to_rgb565(wArgb), chAlpha);
                }
            }
            else
            {
                for(emb_2d_value_t iX = iLeft; iX < iRight; iX += EMB_2D_DRAW_CHUNK)
                {
                    uint16_t hwN = (uint16_t)MIN(iRight - iX, EMB_2D_DRAW_CHUNK);
                    emb_2d_value_t iOff = iX - iLeft;
                    emb_2d_mask_shape_get_row_coverage(&tMask, iX, iY, hwN, chCoverage);
                    for(uint16_t hwIndex = 0; hwIndex < hwN; hwIndex++)
                    {
                        uint32_t wArgb  = pwSrc[iOff + hwIndex];
                        uint8_t  chAlpha = emb_2d_alpha_mul((uint8_t)(wArgb >> 24), chOpacity);
                        chAlpha = emb_2d_alpha_mul(chCoverage[hwIndex], chAlpha);
                        emb_2d_rgb_blend_pixel(&ptRow[iOff + hwIndex],
                                               emb_2d_image_argb8888_to_rgb565(wArgb),
                                               chAlpha);
                    }
                }
            }
        }
        break;

    case EMB_2D_IMAGE_I1:
    case EMB_2D_IMAGE_I2:
    case EMB_2D_IMAGE_I4:
    case EMB_2D_IMAGE_I8:
    {
        /* Indexed formats encode the bits per index in the low nibble. */
        uint32_t wBpp             = (uint32_t)ptImage->chFormat & 0x0FU;
        uint32_t wIndexMask       = (1U << wBpp) - 1U;
        uint32_t wStride          = ((uint32_t)iWidth * wBpp + 7U) >> 3;
        const uint32_t *pwPalette = ptImage->pwPalette;
        uint16_t hwPaletteCount   = ptImage->hwPaletteCount;

        if(NULL == pwPalette || 0 == hwPaletteCount || hwPaletteCount > wIndexMask + 1U)
        {
            return;
        }

        /* Keep the lookup table small and skip setup for tiny clipped regions. */
        uint32_t wPrepared[16];
        bool bPrepare = hwPaletteCount <= 16
                     && (uint32_t)iWidth0 * tClip.tSize.iHeight >= 2U * hwPaletteCount;
        if(bPrepare)
        {
            for(uint16_t hwIndex = 0; hwIndex < hwPaletteCount; hwIndex++)
            {
                wPrepared[hwIndex] = emb_2d_image_prepare_palette_entry(pwPalette[hwIndex],
                                                                        chOpacity);
            }
        }

        bool bMasked = (NULL != ptDsc->ptMask);
        for(emb_2d_value_t iY = iTop; iY < iBottom; iY++)
        {
            const uint8_t *pchSrc = (const uint8_t *)ptImage->pvData
                                  + (uint32_t)(iY - tLocation.iY) * wStride;
            emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iY)
                                  + (iLeft - iSurfaceX);
            uint32_t wBit = (uint32_t)(iLeft - tLocation.iX) * wBpp;

            for(emb_2d_value_t iX = iLeft; iX < iRight; iX += EMB_2D_DRAW_CHUNK)
            {
                uint16_t hwCount = (uint16_t)MIN(iRight - iX, EMB_2D_DRAW_CHUNK);
                if(bMasked)
                {
                    emb_2d_mask_shape_get_row_coverage(&tMask, iX, iY, hwCount, chCoverage);
                }
                emb_2d_color_t *ptTarget = ptRow + (iX - iLeft);

                if(hwPaletteCount > 16)
                {
                    /* Only INDEX8 can have more than 16 entries. */
                    const uint8_t *pchIndices = pchSrc + (wBit >> 3);
                    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++)
                    {
                        uint8_t chIndex = pchIndices[hwIndex];
                        if(chIndex >= hwPaletteCount)
                        {
                            continue;
                        }
                        uint32_t wEntry = emb_2d_image_prepare_palette_entry(pwPalette[chIndex],
                                                                             chOpacity);
                        uint8_t chAlpha = (uint8_t)(wEntry >> 16);
                        if(bMasked)
                        {
                            chAlpha = emb_2d_alpha_mul(chCoverage[hwIndex], chAlpha);
                        }
                        emb_2d_rgb_blend_pixel(&ptTarget[hwIndex], (emb_2d_color_t)wEntry, chAlpha);
                    }
                    wBit += (uint32_t)hwCount * 8U;
                    continue;
                }

                emb_2d_color_t *ptEnd = ptTarget + hwCount;
                const uint8_t *pchCoverage = chCoverage;
                for(; ptTarget != ptEnd; ptTarget++, pchCoverage++, wBit += wBpp)
                {
                    uint32_t wIndex = pchSrc[wBit >> 3];
                    if(8U != wBpp)
                    {
                        wIndex = (wIndex >> (8U - wBpp - (wBit & 7U))) & wIndexMask;
                    }
                    if(wIndex >= hwPaletteCount)
                    {
                        continue;
                    }
                    uint32_t wEntry = bPrepare
                                    ? wPrepared[wIndex]
                                    : emb_2d_image_prepare_palette_entry(pwPalette[wIndex],
                                                                         chOpacity);
                    uint8_t chAlpha = (uint8_t)(wEntry >> 16);
                    if(bMasked)
                    {
                        chAlpha = emb_2d_alpha_mul(*pchCoverage, chAlpha);
                    }
                    emb_2d_rgb_blend_pixel(ptTarget, (emb_2d_color_t)wEntry, chAlpha);
                }
            }
        }
        break;
    }

    default:
        break;
    }
#endif
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
#if EMB_2D_COLOR_FORMAT == 16
/**
 * @brief  convert one RGB888 pixel to RGB565
 * @param  pchSrc: pointer to the three source bytes
 * @return the RGB565 pixel
 */
static inline
emb_2d_color_t emb_2d_image_rgb888_to_rgb565(const uint8_t *pchSrc)
{
    return (emb_2d_color_t)(((pchSrc[0] & 0xF8U) << 8)
                          | ((pchSrc[1] & 0xFCU) << 3)
                          |  (pchSrc[2] >> 3));
}

/**
 * @brief  convert one ARGB8888 pixel to RGB565, dropping its alpha
 * @param  wArgb: the ARGB8888 pixel
 * @return the RGB565 pixel
 */
static inline
emb_2d_color_t emb_2d_image_argb8888_to_rgb565(uint32_t wArgb)
{
    return (emb_2d_color_t)(((wArgb >> 8) & 0xF800U)
                          | ((wArgb >> 5) & 0x07E0U)
                          | ((wArgb >> 3) & 0x001FU));
}

/**
 * @brief  combine a mask coverage with the overall opacity
 * @param  chCoverage: mask coverage, 0..255
 * @param  chOpacity:  overall opacity, 0..255
 * @return coverage * opacity; at full opacity the coverage is returned as-is
 */
static inline
uint8_t emb_2d_image_mask_alpha(uint8_t chCoverage, uint8_t chOpacity)
{
    return (255U == chOpacity)
         ? chCoverage
         : emb_2d_alpha_mul(chCoverage, chOpacity);
}

/**
 * @brief  convert an ARGB8888 palette entry to RGB565 with optional opacity
 * @param  wArgb:     the palette entry
 * @param  chOpacity: the overall opacity, 255 is opaque
 * @return the RGB565 color with the alpha in the high byte
 */
static inline
uint32_t emb_2d_image_prepare_palette_entry(uint32_t wArgb,
                                            uint8_t  chOpacity)
{
    uint32_t wColor = ((wArgb >> 8) & 0xF800U)   /* R */
                    | ((wArgb >> 5) & 0x07E0U)   /* G */
                    | ((wArgb >> 3) & 0x001FU);  /* B */
    uint8_t chAlpha = (uint8_t)(wArgb >> 24);    /* A */
    if(255U != chOpacity)
    {
        chAlpha = emb_2d_alpha_mul(chAlpha, chOpacity);
    }
    return ((uint32_t)chAlpha << 16) | wColor;
}
#endif

/*============================ END ===========================================*/
