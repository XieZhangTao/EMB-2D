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
#include "./widget/emb_2d_bar.h"
#include "./widget/emb_2d_widget_private.h"
#include "./draw/emb_2d_draw_rect.h"

#if EMB_2D_WIDGET_ENABLE_BAR
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static void emb_2d_bar_draw(emb_2d_widget_t  *ptWidget,
                            emb_2d_surface_t *ptSurface);
static void emb_2d_bar_style_edit_begin (emb_2d_widget_t *ptWidget, void *pEdit);
static void emb_2d_bar_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit);

/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t s_tBarVtable = {
    .pfnDraw            = emb_2d_bar_draw,
    .pfnStyleEditBegin  = emb_2d_bar_style_edit_begin,
    .pfnStyleEditCommit = emb_2d_bar_style_edit_commit,
};

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  register the bar widget type and its vtable
 */
void emb_2d_widget_register_bar(void)
{
    emb_2d_widget_register_type(EMB_2D_BAR, &s_tBarVtable);
}

/**
 * @brief  allocate and initialize a bar widget
 * @param  ptParent: parent widget, or NULL for a detached root widget. A
 *                   detached widget joins a display only after the caller
 *                   installs it as the display root or mounts it with
 *                   emb_2d_widget_attach_to_root().
 * @return pointer to the new widget's emb_2d_widget_t, or NULL if pool exhausted
 */
emb_2d_widget_t *emb_2d_bar_create(emb_2d_widget_t *ptParent)
{
    emb_2d_widget_t *ptWidget = emb_2d_widget_allocate(EMB_2D_BAR, ptParent);
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_bar_t *ptBar = (emb_2d_bar_t *)ptWidget;

    /* --- style ------------------------------------------------------------- */
    ptBar->tBackground = (emb_2d_style_background_dsc_t){0};
    ptBar->tIndicator  = (emb_2d_style_indicator_dsc_t){0};

    /* --- unique ------------------------------------------------------------ */
    ptBar->iMinValue = 0;
    ptBar->iValue    = 50;
    ptBar->iMaxValue = 100;

    return ptWidget;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  exclusive right edge of the indicator in screen coordinates
 * @param  ptBar: bar widget to measure
 * @return the edge in screen coordinates; the track's left edge when the bar
 *         sits at its minimum or the range is empty
 * @note   Shared by the draw pass and the style commit so that the repainted
 *         band is measured exactly the way the picture is.
 */
static int32_t emb_2d_bar_fill_end_x_exclusive(const emb_2d_bar_t *ptBar)
{
    const emb_2d_region_t *ptTrack = &ptBar->tWidgetClass.tRegion;

    int32_t iEnd   = ptTrack->tLocation.iX;
    int32_t iRange = (int32_t)ptBar->iMaxValue - ptBar->iMinValue;
    if(iRange > 0 && ptBar->iValue > ptBar->iMinValue)
    {
        int32_t iValue = MIN(ptBar->iValue, ptBar->iMaxValue);
        iEnd += (iValue - ptBar->iMinValue) * ptTrack->tSize.iWidth / iRange;
    }
    return iEnd;
}

/**
 * @brief  construct a horizontal slice spanning [iLeft, iRight)
 * @param  ptRegion: region supplying the y location and the height
 * @param  iLeft:    inclusive left edge of the slice
 * @param  iRight:   exclusive right edge of the slice
 */
static emb_2d_region_t emb_2d_bar_make_span(const emb_2d_region_t *ptRegion,
                                                  int32_t          iLeft,
                                                  int32_t          iRight)
{
    emb_2d_region_t tSpan = {
        .tLocation.iX  = (emb_2d_value_t)iLeft,
        .tLocation.iY  = ptRegion->tLocation.iY,
        .tSize.iWidth  = (emb_2d_value_t)(iRight - iLeft),
        .tSize.iHeight = ptRegion->tSize.iHeight,
    };
    return tSpan;
}

/**
 * @brief  draw the bar's track and indicator into a surface
 * @param  ptWidget:  bar widget to draw
 * @param  ptSurface: destination surface
 */
static void emb_2d_bar_draw(emb_2d_widget_t  *ptWidget,
                            emb_2d_surface_t *ptSurface)
{
    const emb_2d_bar_t    *ptBar   = (const emb_2d_bar_t *)ptWidget;
    const emb_2d_region_t *ptTrack = &ptBar->tWidgetClass.tRegion;

    if(0 == ptBar->tBackground.chOpacity)
    {
        return;
    }

    /* Clip the two segments independently while keeping the full rounded
       track as the geometry for both colors. */
    int32_t iLeft  = ptTrack->tLocation.iX;
    int32_t iRight = iLeft + ptTrack->tSize.iWidth;
    int32_t iSplit = emb_2d_bar_fill_end_x_exclusive(ptBar);
    emb_2d_surface_t tSegment;
    emb_2d_region_t tFill = emb_2d_bar_make_span(ptTrack, iLeft, iSplit);
    emb_2d_region_t tRest = emb_2d_bar_make_span(ptTrack, iSplit, iRight);

    emb_2d_draw_rect_dsc_t tRectDsc = {
        .tFillColor    = ptBar->tIndicator.tColor,
        .chFillOpacity = ptBar->tBackground.chOpacity,
        .chRadius      = ptBar->tBackground.chRadius,
    };

    if(emb_2d_surface_clip(ptSurface, &tFill, &tSegment))
    {
        emb_2d_draw_rect(&tSegment, ptTrack, &tRectDsc);
    }
    if(emb_2d_surface_clip(ptSurface, &tRest, &tSegment))
    {
        tRectDsc.tFillColor = ptBar->tBackground.tColor;
        emb_2d_draw_rect(&tSegment, ptTrack, &tRectDsc);
    }
}

static void emb_2d_bar_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit)
{
    emb_2d_bar_style_edit_t *ptEdit = pEdit;
    const emb_2d_bar_t *ptBar = (const emb_2d_bar_t *)ptWidget;
    const emb_2d_widget_class_t *ptClass = &ptBar->tWidgetClass;

    ptEdit->pos.x       = ptClass->tRegion.tLocation.iX;
    ptEdit->pos.y       = ptClass->tRegion.tLocation.iY;
    ptEdit->size.width  = ptClass->tRegion.tSize.iWidth;
    ptEdit->size.height = ptClass->tRegion.tSize.iHeight;
    ptEdit->align       = (emb_2d_align_t)ptClass->u4Align;
    ptEdit->offsetx     = ptClass->iOffsetX;
    ptEdit->offsety     = ptClass->iOffsetY;
    ptEdit->visible     = ptClass->bIsVisible;

    ptEdit->background.color   = ptBar->tBackground.tColor;
    ptEdit->background.opacity = ptBar->tBackground.chOpacity;
    ptEdit->background.radius  = ptBar->tBackground.chRadius;
    ptEdit->indicator.color    = ptBar->tIndicator.tColor;

    ptEdit->value     = ptBar->iValue;
    ptEdit->min_value = ptBar->iMinValue;
    ptEdit->max_value = ptBar->iMaxValue;
}

static void emb_2d_bar_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit)
{
    const emb_2d_bar_style_edit_t *ptEdit = pEdit;
    emb_2d_bar_t *ptBar = (emb_2d_bar_t *)ptWidget;
    emb_2d_widget_class_t *ptClass = &ptBar->tWidgetClass;

    /* Measured before the layout and the value are replaced, so that the band
       below is the real difference between what is on screen and what will be. */
    int32_t iOldFillEnd = emb_2d_bar_fill_end_x_exclusive(ptBar);

    /* Changing the track itself (colors, opacity, radius) repaints every pixel
       of the bar; changing the value alone only moves the fill edge. */
    bool bPaintChanged = ptBar->tBackground.tColor != ptEdit->background.color
                      || ptBar->tBackground.chOpacity != ptEdit->background.opacity
                      || ptBar->tBackground.chRadius != ptEdit->background.radius
                      || ptBar->tIndicator.tColor != ptEdit->indicator.color;

    ptBar->tBackground.tColor    = ptEdit->background.color;
    ptBar->tBackground.chOpacity = ptEdit->background.opacity;
    ptBar->tBackground.chRadius  = ptEdit->background.radius;
    ptBar->tIndicator.tColor     = ptEdit->indicator.color;

    ptBar->iValue    = ptEdit->value;
    ptBar->iMinValue = ptEdit->min_value;
    ptBar->iMaxValue = ptEdit->max_value;

    const emb_2d_widget_style_change_t tChange = {
        .tPosition      = {ptEdit->pos.x, ptEdit->pos.y},
        .tSize          = {ptEdit->size.width, ptEdit->size.height},
        .tAlign         = ptEdit->align,
        .iOffsetX       = ptEdit->offsetx,
        .iOffsetY       = ptEdit->offsety,
        .bVisible       = ptEdit->visible,
        .bPaintChanged  = bPaintChanged,
    };
    if(!emb_2d_widget_commit_style(ptWidget, &tChange))
    {
        return;
    }

    int32_t iNewFillEnd = emb_2d_bar_fill_end_x_exclusive(ptBar);
    if(iOldFillEnd != iNewFillEnd)
    {
        /* Both pictures fill from the same left edge, so the band between the
           old and the new edge is all that differs. */
        int32_t iBandLeft  = MIN(iOldFillEnd, iNewFillEnd);
        int32_t iBandRight = MAX(iOldFillEnd, iNewFillEnd);
        emb_2d_region_t tBand = emb_2d_bar_make_span(&ptClass->tRegion, iBandLeft, iBandRight);
        emb_2d_widget_invalidate_region(ptClass, &tBand);
    }
}

/*============================ END ===========================================*/
#endif /* EMB_2D_WIDGET_ENABLE_BAR */
