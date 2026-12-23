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
#include "./widget/emb_2d_label.h"
#include "./widget/emb_2d_widget_private.h"
#include "./draw/emb_2d_draw_rect.h"
#include "./draw/emb_2d_draw_text.h"
#include "./font/emb_2d_font.h"
#include "./font/emb_2d_text_metrics.h"

#if EMB_2D_WIDGET_ENABLE_LABEL
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
EMB_2D_FONT_DECLARE(EMB_2D_FONT_DEFAULT);

/*============================ PROTOTYPES ====================================*/
static bool emb_2d_label_resolve_size(emb_2d_widget_t *ptWidget, emb_2d_size_t *ptSize);
static void emb_2d_label_draw(emb_2d_widget_t *ptWidget, emb_2d_surface_t *ptSurface);
static void emb_2d_label_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit);
static void emb_2d_label_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit);

/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t s_tLabelVtable = {
    .pfnResolveSize     = emb_2d_label_resolve_size,
    .pfnDraw            = emb_2d_label_draw,
    .pfnStyleEditBegin  = emb_2d_label_style_edit_begin,
    .pfnStyleEditCommit = emb_2d_label_style_edit_commit,
};

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  register the label widget type and its vtable
 */
void emb_2d_widget_register_label(void)
{
    emb_2d_widget_register_type(EMB_2D_LABEL, &s_tLabelVtable);
}

/**
 * @brief  allocate and initialize a label widget
 * @param  ptParent: parent widget, or NULL for a detached label
 * @return pointer to the new widget's emb_2d_widget_t, or NULL if pool exhausted
 */
emb_2d_widget_t *emb_2d_label_create(emb_2d_widget_t *ptParent)
{
    emb_2d_widget_t *ptWidget = emb_2d_widget_allocate(EMB_2D_LABEL, ptParent);
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_label_t *ptLabel = (emb_2d_label_t *)ptWidget;

    /* --- style ----------------------------------------------------------- */
    ptLabel->tBackground = (emb_2d_style_background_dsc_t){0};
    ptLabel->tText = (emb_2d_style_text_dsc_t){
        .chOpacity = 255,
        .chAlign   = EMB_2D_ALIGN_TOP_LEFT,
    };
    ptLabel->ptFont  = &EMB_2D_FONT_DEFAULT;
    ptLabel->pchText = "";
    ptLabel->tRequestedSize = (emb_2d_size_t){0};
    ptLabel->tTextSize      = (emb_2d_size_t){0};
    ptLabel->chTextLeft     = 0;
    ptLabel->chTextTop      = 0;
    ptLabel->iGlyphTop      = 0;
    ptLabel->iGlyphBottom   = 0;

    return ptWidget;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  measure the text and cache its size, offsets and glyph extents
 * @param  ptLabel:        label whose text metrics are updated
 * @param  tRequestedSize: requested label size, with zero indicating automatic sizing
 * @note   Each automatic dimension uses the text bounds. Each fixed dimension
 *         uses the measured layout size for text alignment.
 */
static void emb_2d_label_update_metrics(emb_2d_label_t *ptLabel, emb_2d_size_t tRequestedSize)
{
    emb_2d_text_metrics_t tMetrics = emb_2d_text_measure(ptLabel->ptFont,
                                                         ptLabel->pchText,
                                                         ptLabel->tText.chLetterSpace,
                                                         ptLabel->tText.chLineSpace);
    ptLabel->tTextSize.iWidth  = 0 == tRequestedSize.iWidth  ? tMetrics.tBounds.tSize.iWidth
                                                             : tMetrics.tSize.iWidth;
    ptLabel->tTextSize.iHeight = 0 == tRequestedSize.iHeight ? tMetrics.tBounds.tSize.iHeight
                                                             : tMetrics.tSize.iHeight;
    /* Advances and spacing are nonnegative, so only int8_t glyph offsets
       can push a glyph left or above the text origin. */
    ptLabel->chTextLeft   = (int8_t)tMetrics.tBounds.tLocation.iX;
    ptLabel->chTextTop    = (int8_t)tMetrics.tBounds.tLocation.iY;
    ptLabel->iGlyphTop    = tMetrics.iGlyphTop;
    ptLabel->iGlyphBottom = tMetrics.iGlyphBottom;
}

/**
 * @brief  resolve automatic label dimensions from the cached text size
 * @param  ptWidget: label widget that stores the original size request
 * @param  ptSize:   requested size, with zero dimensions filled in place
 * @return true if either dimension switched between automatic and fixed sizing
 */
static bool emb_2d_label_resolve_size(emb_2d_widget_t *ptWidget, emb_2d_size_t *ptSize)
{
    emb_2d_label_t *ptLabel = &ptWidget->tLabel;
    bool bModeChanged = (0 == ptLabel->tRequestedSize.iWidth) != (0 == ptSize->iWidth)
                     || (0 == ptLabel->tRequestedSize.iHeight) != (0 == ptSize->iHeight);
    if(bModeChanged)
    {
        emb_2d_label_update_metrics(ptLabel, *ptSize);
    }
    ptLabel->tRequestedSize = *ptSize;
    if(0 == ptSize->iWidth)
    {
        ptSize->iWidth = ptLabel->tTextSize.iWidth;
    }
    if(0 == ptSize->iHeight)
    {
        ptSize->iHeight = ptLabel->tTextSize.iHeight;
    }
    return bModeChanged;
}

/**
 * @brief  draw the label's background and text into a surface
 * @param  ptWidget:  label widget to draw
 * @param  ptSurface: destination surface
 * @note   The text is aligned within the full label region and clipped to
 *         its intersection with the destination surface.
 */
static void emb_2d_label_draw(emb_2d_widget_t *ptWidget, emb_2d_surface_t *ptSurface)
{
    const emb_2d_label_t *ptLabel = (const emb_2d_label_t *)ptWidget;
    const emb_2d_region_t *ptRegion = &ptLabel->tWidgetClass.tRegion;
    const emb_2d_style_background_dsc_t *ptBackground = &ptLabel->tBackground;
    const emb_2d_style_text_dsc_t *ptText = &ptLabel->tText;

    if(0 != ptBackground->chOpacity)
    {
        emb_2d_draw_rect_dsc_t tRectDsc = {
            .tFillColor    = ptBackground->tColor,
            .chFillOpacity = ptBackground->chOpacity,
            .chRadius      = ptBackground->chRadius,
        };
        emb_2d_draw_rect(ptSurface, ptRegion, &tRectDsc);
    }

    emb_2d_surface_t tTextSurface;
    if(    0 == ptText->chOpacity
        || NULL == ptLabel->ptFont
        || NULL == ptLabel->pchText
        || '\0' == *ptLabel->pchText
        || ptLabel->iGlyphTop >= ptLabel->iGlyphBottom
        || !emb_2d_surface_clip(ptSurface, ptRegion, &tTextSurface))
    {
        return;
    }

    emb_2d_region_t tTextRegion = {.tLocation = ptRegion->tLocation};
    bool bAutoWidth  = 0 == ptLabel->tRequestedSize.iWidth;
    bool bAutoHeight = 0 == ptLabel->tRequestedSize.iHeight;
    if(EMB_2D_ALIGN_TOP_LEFT != ptText->chAlign)
    {
        tTextRegion.tSize.iWidth = bAutoWidth ? ptRegion->tSize.iWidth
            : MIN(ptLabel->tTextSize.iWidth, ptRegion->tSize.iWidth);
        tTextRegion.tSize.iHeight = bAutoHeight ? ptRegion->tSize.iHeight
            : MIN(ptLabel->tTextSize.iHeight, ptRegion->tSize.iHeight);
        emb_2d_position_align_region(&tTextRegion, ptRegion, ptText->chAlign, 0, 0);
    }

    int32_t iTextX = tTextRegion.tLocation.iX
                   - (bAutoWidth ? ptLabel->chTextLeft : 0);
    int32_t iTextY = tTextRegion.tLocation.iY
                   - (bAutoHeight ? ptLabel->chTextTop : 0);
    if(iTextX > INT16_MAX || iTextY > INT16_MAX)
    {
        return;
    }

    emb_2d_draw_text_dsc_t tTextDsc = {
        .tColor       = ptText->tColor,
        .chOpacity    = ptText->chOpacity,
        .iLineSpace   = ptText->chLineSpace,
        .iLetterSpace = ptText->chLetterSpace,
        .iGlyphTop    = ptLabel->iGlyphTop,
        .iGlyphBottom = ptLabel->iGlyphBottom,
    };
    emb_2d_draw_text(&tTextSurface,
                     ptLabel->ptFont,
                     ptLabel->pchText,
                     (emb_2d_location_t){(emb_2d_value_t)iTextX, (emb_2d_value_t)iTextY},
                     &tTextDsc);
}

/**
 * @brief  copy the label's layout, visibility and styles into the edit buffer
 * @param  ptWidget: label widget whose values are being edited
 * @param  pEdit:    destination emb_2d_label_style_edit_t buffer
 * @note   Text is write-only so reassigning the same buffer requests a refresh.
 */
static void emb_2d_label_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit)
{
    const emb_2d_label_t *ptLabel = (const emb_2d_label_t *)ptWidget;
    const emb_2d_widget_class_t *ptClass = &ptLabel->tWidgetClass;
    emb_2d_label_style_edit_t *ptEdit = pEdit;

    ptEdit->pos.x       = ptClass->tRegion.tLocation.iX;
    ptEdit->pos.y       = ptClass->tRegion.tLocation.iY;
    ptEdit->size.width  = ptLabel->tRequestedSize.iWidth;
    ptEdit->size.height = ptLabel->tRequestedSize.iHeight;
    ptEdit->align       = (emb_2d_align_t)ptClass->u4Align;
    ptEdit->offsetx     = ptClass->iOffsetX;
    ptEdit->offsety     = ptClass->iOffsetY;
    ptEdit->visible     = ptClass->bIsVisible;

    ptEdit->background.color   = ptLabel->tBackground.tColor;
    ptEdit->background.opacity = ptLabel->tBackground.chOpacity;
    ptEdit->background.radius  = ptLabel->tBackground.chRadius;

    ptEdit->color       = ptLabel->tText.tColor;
    ptEdit->opacity     = ptLabel->tText.chOpacity;
    ptEdit->lineSpace   = ptLabel->tText.chLineSpace;
    ptEdit->letterSpace = ptLabel->tText.chLetterSpace;
    ptEdit->textAlign   = ptLabel->tText.chAlign;

    ptEdit->font = ptLabel->ptFont;
    ptEdit->text = NULL;
}

/**
 * @brief  apply the edited layout, visibility, styles, font and text
 * @param  ptWidget: label widget receiving the values
 * @param  pEdit:    source emb_2d_label_style_edit_t buffer
 * @note   Paint changes mark the label region dirty when layout and visibility
 *         stay the same. Changes to layout or visibility mark their own regions.
 */
static void emb_2d_label_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit)
{
    const emb_2d_label_style_edit_t *ptEdit = pEdit;
    emb_2d_label_t *ptLabel = (emb_2d_label_t *)ptWidget;
    const emb_2d_size_t tSize = {ptEdit->size.width, ptEdit->size.height};

    bool bTextMetricsChanged = ptLabel->tText.chLineSpace != ptEdit->lineSpace
                            || ptLabel->tText.chLetterSpace != ptEdit->letterSpace
                            || ptLabel->ptFont != ptEdit->font;
    if(NULL != ptEdit->text)
    {
        ptLabel->pchText = ptEdit->text;
        bTextMetricsChanged = true;
    }

    bool bSizingModeChanged = (0 == ptLabel->tRequestedSize.iWidth) != (0 == tSize.iWidth)
                           || (0 == ptLabel->tRequestedSize.iHeight) != (0 == tSize.iHeight);
    bool bPaintChanged = ptLabel->tBackground.tColor != ptEdit->background.color
                      || ptLabel->tBackground.chOpacity != ptEdit->background.opacity
                      || ptLabel->tBackground.chRadius != ptEdit->background.radius
                      || ptLabel->tText.tColor != ptEdit->color
                      || ptLabel->tText.chOpacity != ptEdit->opacity
                      || ptLabel->tText.chAlign != ptEdit->textAlign
                      || bTextMetricsChanged;

    ptLabel->tBackground.tColor    = ptEdit->background.color;
    ptLabel->tBackground.chOpacity = ptEdit->background.opacity;
    ptLabel->tBackground.chRadius  = ptEdit->background.radius;

    ptLabel->tText = (emb_2d_style_text_dsc_t){
        .tColor        = ptEdit->color,
        .chOpacity     = ptEdit->opacity,
        .chLineSpace   = ptEdit->lineSpace,
        .chLetterSpace = ptEdit->letterSpace,
        .chAlign       = ptEdit->textAlign,
    };

    ptLabel->ptFont = ptEdit->font;
    if(bTextMetricsChanged && !bSizingModeChanged)
    {
        emb_2d_label_update_metrics(ptLabel, tSize);
    }

    const emb_2d_widget_style_change_t tChange = {
        .tPosition      = {ptEdit->pos.x, ptEdit->pos.y},
        .tSize          = tSize,
        .tAlign         = ptEdit->align,
        .iOffsetX       = ptEdit->offsetx,
        .iOffsetY       = ptEdit->offsety,
        .bVisible       = ptEdit->visible,
        .bPaintChanged  = bPaintChanged,
    };
    emb_2d_widget_commit_style(ptWidget, &tChange);
}

/*============================ END ===========================================*/
#endif /* EMB_2D_WIDGET_ENABLE_LABEL */
