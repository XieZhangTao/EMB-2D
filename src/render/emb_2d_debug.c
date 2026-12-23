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
#include "./render/emb_2d_debug.h"
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
#   include "./widget/emb_2d_widget_private.h"
#   include "./font/emb_2d_font.h"
#endif
#if EMB_2D_DEBUG_SHOW_DIRTY_REGIONS
#   include "./core/emb_2d_region.h"
#endif

/*============================ MACROS ========================================*/
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
/* Overlays share the bottom edge of the screen. */
#   define EMB_2D_DEBUG_PANEL_COUNT (EMB_2D_DEBUG_SHOW_FPS + EMB_2D_DEBUG_SHOW_WIDGET_POOL)
#endif

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
EMB_2D_FONT_DECLARE(EMB_2D_FONT_DEFAULT);
#endif

/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
#if EMB_2D_DEBUG_SHOW_FPS || EMB_2D_DEBUG_SHOW_WIDGET_POOL
/**
 * @brief  size one debug overlay panel from the screen and column count
 * @param  ptDisplay: display providing the screen size
 * @param  iColumns:  number of monospace columns the text needs
 * @return panel size in pixels
 */
static emb_2d_size_t emb_2d_debug_panel_size(const emb_2d_display_t *ptDisplay,
                                                   emb_2d_value_t    iColumns)
{
    emb_2d_value_t iWidth = ptDisplay->tScreenPixels.iWidth / EMB_2D_DEBUG_PANEL_COUNT;
    emb_2d_value_t iHeight = EMB_2D_FONT_DEFAULT.chLineHeight * 2 + 4;
    return (emb_2d_size_t){
        .iWidth  = MIN(iWidth, iColumns * 10 + 16),
        .iHeight = MIN(ptDisplay->tScreenPixels.iHeight, iHeight),
    };
}

/**
 * @brief  configure a detached overlay label for the current screen size
 * @param  ptWidget:  display-owned label, or NULL if allocation failed
 * @param  pchText:    text buffer owned by the display's debug state
 * @param  tPosition:  fixed screen position of the panel
 * @param  tSize:      fixed panel size
 */
static void emb_2d_debug_label_configure(emb_2d_widget_t  *ptWidget,
                                         char             *pchText,
                                         emb_2d_location_t tPosition,
                                         emb_2d_size_t     tSize)
{
    emb_2d_widget_edit(label, ptWidget)
    {
        _->pos.x = tPosition.iX;
        _->pos.y = tPosition.iY;
        _->size.width = tSize.iWidth;
        _->size.height = tSize.iHeight;
        _->text = pchText;
        _->background.color = rgb(0, 0, 0);
        _->background.opacity = 150;
        _->background.radius = 6;
        _->color = rgb(255, 255, 255);
        _->textAlign = EMB_2D_ALIGN_CENTER;
    }
}

/**
 * @brief  draw an overlay panel clipped to the destination surface
 * @param  ptWidget:  panel label, or NULL when the overlay is unavailable
 * @param  ptSurface: destination surface
 */
static void emb_2d_debug_panel_draw(emb_2d_widget_t  *ptWidget,
                                    emb_2d_surface_t *ptSurface)
{
    if(NULL == ptWidget)
    {
        return;
    }
    emb_2d_widget_draw(&ptWidget->tWidgetClass, ptSurface);
}

/**
 * @brief  clear an overlay's dirty flag when ptRegion covers it
 * @return true when the dirty flag was cleared
 */
static bool emb_2d_debug_panel_region_loaded(const emb_2d_widget_t *ptWidget,
                                             bool                   bIsDirty,
                                             const emb_2d_region_t *ptRegion)
{
    if(    !bIsDirty
        || NULL == ptWidget
        || !emb_2d_region_contains(ptRegion,
                                   &ptWidget->tLabel.tWidgetClass.tRegion))
    {
        return false;
    }
    return true;
}

/**
 * @brief  take an overlay's pending dirty region, aligned for the PFB pipeline
 * @return true when the overlay was dirty and *ptRegion was filled
 */
static bool emb_2d_debug_panel_take_region(const emb_2d_widget_t *ptWidget,
                                           bool                  *pbIsDirty,
                                           emb_2d_region_t       *ptRegion,
                                           uint8_t                chWidthAlignMask,
                                           uint8_t                chHeightAlignMask)
{
    if(!*pbIsDirty || NULL == ptWidget)
    {
        return false;
    }
    *ptRegion = ptWidget->tLabel.tWidgetClass.tRegion;
    emb_2d_region_align_outward(ptRegion, chWidthAlignMask, chHeightAlignMask);
    *pbIsDirty = false;
    return true;
}

void emb_2d_debug_panels_init(emb_2d_display_t *ptDisplay)
{
#if EMB_2D_DEBUG_SHOW_FPS
    emb_2d_debug_fps_init(ptDisplay);
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_debug_pool_init(ptDisplay);
#endif
}

void emb_2d_debug_panels_resize(emb_2d_display_t *ptDisplay)
{
#if EMB_2D_DEBUG_SHOW_FPS
    if(NULL != ptDisplay->tDebugFps.ptLabel)
    {
        emb_2d_debug_fps_init(ptDisplay);
    }
#endif
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    if(NULL != ptDisplay->tDebugPool.ptLabel)
    {
        emb_2d_debug_pool_init(ptDisplay);
    }
#endif
}

#endif /* shared helpers */

/*============================ FPS OVERLAY ===================================*/
#if EMB_2D_DEBUG_SHOW_FPS
void emb_2d_debug_fps_init(emb_2d_display_t *ptDisplay)
{
    emb_2d_debug_fps_t *ptDebug = &ptDisplay->tDebugFps;
    emb_2d_size_t tSize = emb_2d_debug_panel_size(ptDisplay, 8);
    emb_2d_location_t tPosition = {
        .iX = ptDisplay->tScreenPixels.iWidth - tSize.iWidth,
        .iY = ptDisplay->tScreenPixels.iHeight - tSize.iHeight,
    };
    if(NULL == ptDebug->ptLabel)
    {
        ptDebug->ptLabel = emb_2d_label_create(NULL);
    }
    emb_2d_debug_label_configure(ptDebug->ptLabel, ptDebug->chText, tPosition, tSize);
}

void emb_2d_debug_fps_update(emb_2d_display_t *ptDisplay)
{
    emb_2d_debug_fps_t *ptDebug = &ptDisplay->tDebugFps;
    if(NULL == ptDebug->ptLabel)
    {
        return;
    }

    uint32_t wNow = emb_get_ticks();
    uint32_t wElapsed = wNow - ptDebug->wTimestamp;
    if(('\0' != ptDebug->chText[0]) && (wElapsed < 1000u))
    {
        return;
    }

    uint32_t wFps = 0;
    uint32_t wCpuUsage = 0;
    if('\0' != ptDebug->chText[0])
    {
        wFps = (uint32_t)(((uint64_t)ptDebug->wFrameCount * 1000u + wElapsed / 2u)
                         / wElapsed);
        wCpuUsage = (uint32_t)(((uint64_t)ptDebug->wBusyTimeMs * 100u + wElapsed / 2u)
                              / wElapsed);
    }

    ptDebug->wTimestamp  = wNow;
    ptDebug->wFrameCount = 0;
    ptDebug->wBusyTimeMs = 0;

    if(    '\0' == ptDebug->chText[0]
        || wFps != ptDebug->wFps
        || wCpuUsage != ptDebug->chCpuUsage)
    {
        ptDebug->wFps = wFps;
        ptDebug->chCpuUsage = (uint8_t)wCpuUsage;
        snprintf(ptDebug->chText, sizeof(ptDebug->chText), "FPS %4lu\nCPU %3lu%%",
                 (unsigned long)wFps, (unsigned long)wCpuUsage);
        emb_2d_widget_edit(label, ptDebug->ptLabel)
        {
            _->text = ptDebug->chText;
        }
        ptDebug->bIsDirty = true;
    }
}

void emb_2d_debug_fps_draw(emb_2d_display_t *ptDisplay,
                           emb_2d_surface_t *ptSurface)
{
    emb_2d_debug_panel_draw(ptDisplay->tDebugFps.ptLabel, ptSurface);
}

void emb_2d_debug_fps_region_loaded(emb_2d_display_t *ptDisplay,
                                    const emb_2d_region_t *ptRegion)
{
    emb_2d_debug_fps_t *ptDebug = &ptDisplay->tDebugFps;
    if(emb_2d_debug_panel_region_loaded(ptDebug->ptLabel,
                                        ptDebug->bIsDirty,
                                        ptRegion))
    {
        ptDebug->bIsDirty = false;
    }
}

bool emb_2d_debug_fps_take_region(emb_2d_display_t *ptDisplay,
                                  emb_2d_region_t  *ptRegion,
                                  uint8_t           chWidthAlignMask,
                                  uint8_t           chHeightAlignMask)
{
    emb_2d_debug_fps_t *ptDebug = &ptDisplay->tDebugFps;
    return emb_2d_debug_panel_take_region(ptDebug->ptLabel,
                                          &ptDebug->bIsDirty,
                                          ptRegion,
                                          chWidthAlignMask,
                                          chHeightAlignMask);
}
#endif /* EMB_2D_DEBUG_SHOW_FPS */

/*============================ WIDGET POOL OVERLAY ===========================*/
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
void emb_2d_debug_pool_init(emb_2d_display_t *ptDisplay)
{
    emb_2d_debug_pool_t *ptDebug = &ptDisplay->tDebugPool;
    emb_2d_value_t iColumns = 8;
    if(EMB_2D_WIDGET_POOL_SIZE >= 1000)
    {
        iColumns = EMB_2D_WIDGET_POOL_SIZE >= 10000 ? 11 : 9;
    }
    emb_2d_size_t tSize = emb_2d_debug_panel_size(ptDisplay, iColumns);
    emb_2d_location_t tPosition = {
        .iX = 0,
        .iY = ptDisplay->tScreenPixels.iHeight - tSize.iHeight,
    };
    if(NULL == ptDebug->ptLabel)
    {
        ptDebug->ptLabel = emb_2d_label_create(NULL);
        if(NULL != ptDebug->ptLabel)
        {
            emb_2d_widget_pool_reserve_debug_slot();
        }
    }
    emb_2d_debug_label_configure(ptDebug->ptLabel, ptDebug->chText, tPosition, tSize);
}

void emb_2d_debug_pool_update(emb_2d_display_t *ptDisplay)
{
    emb_2d_debug_pool_t *ptDebug = &ptDisplay->tDebugPool;
    if(NULL == ptDebug->ptLabel)
    {
        return;
    }

    uint32_t wUsed = emb_2d_widget_pool_get_used();
    if('\0' == ptDebug->chText[0] || wUsed != ptDebug->wUsed)
    {
        ptDebug->wUsed = wUsed;
        snprintf(ptDebug->chText, sizeof(ptDebug->chText), "WIDGETS\n%lu/%lu",
                 (unsigned long)wUsed, (unsigned long)EMB_2D_WIDGET_POOL_SIZE);
        emb_2d_widget_edit(label, ptDebug->ptLabel)
        {
            _->text = ptDebug->chText;
        }
        ptDebug->bIsDirty = true;
    }
}

void emb_2d_debug_pool_draw(emb_2d_display_t *ptDisplay,
                            emb_2d_surface_t *ptSurface)
{
    emb_2d_debug_panel_draw(ptDisplay->tDebugPool.ptLabel, ptSurface);
}

void emb_2d_debug_pool_region_loaded(emb_2d_display_t *ptDisplay,
                                     const emb_2d_region_t *ptRegion)
{
    emb_2d_debug_pool_t *ptDebug = &ptDisplay->tDebugPool;
    if(emb_2d_debug_panel_region_loaded(ptDebug->ptLabel,
                                        ptDebug->bIsDirty,
                                        ptRegion))
    {
        ptDebug->bIsDirty = false;
    }
}

bool emb_2d_debug_pool_take_region(emb_2d_display_t *ptDisplay,
                                   emb_2d_region_t  *ptRegion,
                                   uint8_t           chWidthAlignMask,
                                   uint8_t           chHeightAlignMask)
{
    emb_2d_debug_pool_t *ptDebug = &ptDisplay->tDebugPool;
    return emb_2d_debug_panel_take_region(ptDebug->ptLabel,
                                          &ptDebug->bIsDirty,
                                          ptRegion,
                                          chWidthAlignMask,
                                          chHeightAlignMask);
}
#endif /* EMB_2D_DEBUG_SHOW_WIDGET_POOL */

/*============================ DIRTY REGION OVERLAY ==========================*/
#if EMB_2D_DEBUG_SHOW_DIRTY_REGIONS
void emb_2d_debug_draw_dirty_region(emb_2d_display_t *ptDisplay)
{
    if(ptDisplay->bIsDebugRegion)
    {
        return;
    }
    emb_2d_surface_t *ptSurface = ptDisplay->ptCurrentSurface;
    const emb_2d_region_t *ptDirtyRegion = &ptDisplay->ptPFBPipeline->tDirtyRegion;
    emb_2d_color_t tColor = rgb(255, 0, 0);
    emb_2d_value_t iSurfaceLeft = ptSurface->tBounds.tLocation.iX;
    emb_2d_value_t iSurfaceTop = ptSurface->tBounds.tLocation.iY;
    emb_2d_value_t iSurfaceRight = iSurfaceLeft + ptSurface->tBounds.tSize.iWidth - 1;
    emb_2d_value_t iSurfaceBottom = iSurfaceTop + ptSurface->tBounds.tSize.iHeight - 1;
    emb_2d_value_t iDirtyLeft = ptDirtyRegion->tLocation.iX;
    emb_2d_value_t iDirtyTop = ptDirtyRegion->tLocation.iY;
    emb_2d_value_t iDirtyRight = iDirtyLeft + ptDirtyRegion->tSize.iWidth - 1;
    emb_2d_value_t iDirtyBottom = iDirtyTop + ptDirtyRegion->tSize.iHeight - 1;

    emb_2d_value_t iLeft = MAX(iSurfaceLeft, iDirtyLeft);
    emb_2d_value_t iRight = MIN(iSurfaceRight, iDirtyRight);
    emb_2d_value_t iTop = MAX(iSurfaceTop, iDirtyTop);
    emb_2d_value_t iBottom = MIN(iSurfaceBottom, iDirtyBottom);

    if(iDirtyLeft >= iSurfaceLeft && iDirtyLeft <= iSurfaceRight)
    {
        for(emb_2d_value_t iY = iTop; iY <= iBottom; iY++)
        {
            emb_2d_surface_get_row_ptr(ptSurface, iY)[iDirtyLeft - iSurfaceLeft] = tColor;
        }
    }

    if(iDirtyRight >= iSurfaceLeft && iDirtyRight <= iSurfaceRight)
    {
        for(emb_2d_value_t iY = iTop; iY <= iBottom; iY++)
        {
            emb_2d_surface_get_row_ptr(ptSurface, iY)[iDirtyRight - iSurfaceLeft] = tColor;
        }
    }

    if(iDirtyTop >= iSurfaceTop && iDirtyTop <= iSurfaceBottom)
    {
        emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iDirtyTop);
        for(emb_2d_value_t iX = iLeft; iX <= iRight; iX++)
        {
            ptRow[iX - iSurfaceLeft] = tColor;
        }
    }

    if(iDirtyBottom >= iSurfaceTop && iDirtyBottom <= iSurfaceBottom)
    {
        emb_2d_color_t *ptRow = emb_2d_surface_get_row_ptr(ptSurface, iDirtyBottom);
        for(emb_2d_value_t iX = iLeft; iX <= iRight; iX++)
        {
            ptRow[iX - iSurfaceLeft] = tColor;
        }
    }
}
#endif /* EMB_2D_DEBUG_SHOW_DIRTY_REGIONS */

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
