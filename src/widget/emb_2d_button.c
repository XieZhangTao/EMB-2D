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
#include "./widget/emb_2d_button.h"
#include "./widget/emb_2d_widget_private.h"
#include "./draw/emb_2d_draw_rect.h"

#if EMB_2D_WIDGET_ENABLE_BUTTON
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ PROTOTYPES ====================================*/
static void emb_2d_button_draw(emb_2d_widget_t  *ptWidget,
                               emb_2d_surface_t *ptSurface);
static void emb_2d_button_style_edit_begin (emb_2d_widget_t *ptWidget, void *pEdit);
static void emb_2d_button_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit);

/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t s_tButtonVtable = {
    .pfnDraw            = emb_2d_button_draw,
    .pfnStyleEditBegin  = emb_2d_button_style_edit_begin,
    .pfnStyleEditCommit = emb_2d_button_style_edit_commit,
};

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  register the button widget type and its vtable
 */
void emb_2d_widget_register_button(void)
{
    emb_2d_widget_register_type(EMB_2D_BUTTON, &s_tButtonVtable);
}

/**
 * @brief  allocate and initialize a button widget
 * @param  ptParent: parent widget, or NULL for a detached root widget. A
 *                   detached widget joins a display only after the caller
 *                   installs it as the display root or mounts it with
 *                   emb_2d_widget_attach_to_root().
 * @return pointer to the new widget's emb_2d_widget_t, or NULL if pool exhausted
 */
emb_2d_widget_t *emb_2d_button_create(emb_2d_widget_t *ptParent)
{
    emb_2d_widget_t *ptWidget = emb_2d_widget_allocate(EMB_2D_BUTTON, ptParent);
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_button_t *ptButton = (emb_2d_button_t *)ptWidget;

    /* --- style ------------------------------------------------------------- */
    ptButton->tBackground = (emb_2d_style_background_dsc_t){0};
    ptButton->tBorder     = (emb_2d_style_border_dsc_t){0};
    ptButton->tFocus      = (emb_2d_style_focus_dsc_t){0};

    return ptWidget;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  draw the button widget
 * @param  ptWidget: button widget to draw
 * @param  ptSurface: surface to draw on
 */
static void emb_2d_button_draw(emb_2d_widget_t  *ptWidget,
                               emb_2d_surface_t *ptSurface)
{
    const emb_2d_button_t *ptButton = (const emb_2d_button_t *)ptWidget;
    const emb_2d_style_background_dsc_t *ptBackground = &ptButton->tBackground;
    const emb_2d_style_border_dsc_t     *ptBorder     = &ptButton->tBorder;

    emb_2d_draw_rect_dsc_t tRectDsc = {
        .tFillColor      = ptBackground->tColor,
        .chFillOpacity   = ptBackground->chOpacity,
        .chRadius        = ptBackground->chRadius,
        .tBorderColor    = ptBorder->tColor,
        .chBorderOpacity = ptBorder->chOpacity,
        .chBorderWidth   = ptBorder->chWidth,
    };

    if(ptButton->tWidgetClass.u8StateMask & EMB_2D_STATE_FOCUSED)
    {
        const emb_2d_style_focus_dsc_t *ptFocus = &ptButton->tFocus;
        tRectDsc.tFillColor       = ptFocus->tBackgroundColor;
        tRectDsc.tBorderColor     = ptFocus->tBorderColor;
        tRectDsc.chBorderWidth    = ptFocus->chBorderWidth;
        tRectDsc.chBorderOpacity  = 255;
        tRectDsc.tOutlineColor    = ptFocus->tOutlineColor;
        tRectDsc.chOutlineWidth   = ptFocus->chOutlineWidth;
        tRectDsc.chOutlinePadding = ptFocus->chOutlinePadding;
        tRectDsc.chOutlineOpacity = 255;
    }

    emb_2d_draw_rect(ptSurface, &ptButton->tWidgetClass.tRegion, &tRectDsc);
}

/**
 * @brief  copy the button's layout, visibility and styles into the edit buffer
 * @param  ptWidget: button widget whose values are being edited
 * @param  pEdit:    destination emb_2d_button_style_edit_t buffer
 * @note   Every member starts at its current value, so the caller only has to
 *         write the ones it wants to change.
 */
static void emb_2d_button_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit)
{
    emb_2d_button_style_edit_t *ptEdit = pEdit;
    const emb_2d_button_t *ptButton = (const emb_2d_button_t *)ptWidget;
    const emb_2d_widget_class_t *ptClass = &ptButton->tWidgetClass;

    ptEdit->pos.x       = ptClass->tRegion.tLocation.iX;
    ptEdit->pos.y       = ptClass->tRegion.tLocation.iY;
    ptEdit->size.width  = ptClass->tRegion.tSize.iWidth;
    ptEdit->size.height = ptClass->tRegion.tSize.iHeight;
    ptEdit->align       = (emb_2d_align_t)ptClass->u4Align;
    ptEdit->offsetx     = ptClass->iOffsetX;
    ptEdit->offsety     = ptClass->iOffsetY;
    ptEdit->visible     = ptClass->bIsVisible;

    ptEdit->background.color   = ptButton->tBackground.tColor;
    ptEdit->background.opacity = ptButton->tBackground.chOpacity;
    ptEdit->background.radius  = ptButton->tBackground.chRadius;

    ptEdit->border.color   = ptButton->tBorder.tColor;
    ptEdit->border.opacity = ptButton->tBorder.chOpacity;
    ptEdit->border.width   = ptButton->tBorder.chWidth;

    ptEdit->focused                = 0 != (ptClass->u8StateMask & EMB_2D_STATE_FOCUSED);
    ptEdit->focus.background_color = ptButton->tFocus.tBackgroundColor;
    ptEdit->focus.border_color     = ptButton->tFocus.tBorderColor;
    ptEdit->focus.outline_color    = ptButton->tFocus.tOutlineColor;
    ptEdit->focus.border_width     = ptButton->tFocus.chBorderWidth;
    ptEdit->focus.outline_width    = ptButton->tFocus.chOutlineWidth;
    ptEdit->focus.outline_padding  = ptButton->tFocus.chOutlinePadding;
}

/**
 * @brief  apply the edited layout, visibility and focus styles
 * @param  ptWidget: button widget receiving the values
 * @param  pEdit:    source emb_2d_button_style_edit_t buffer
 */
static void emb_2d_button_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit)
{
    const emb_2d_button_style_edit_t *ptEdit = pEdit;
    emb_2d_button_t *ptButton = (emb_2d_button_t *)ptWidget;
    emb_2d_widget_class_t *ptClass = &ptButton->tWidgetClass;
    emb_2d_style_background_dsc_t *ptBackground = &ptButton->tBackground;
    emb_2d_style_border_dsc_t     *ptBorder     = &ptButton->tBorder;
    emb_2d_style_focus_dsc_t      *ptFocus      = &ptButton->tFocus;

    /* --- style ------------------------------------------------------------- */
    bool bFocused = 0 != (ptClass->u8StateMask & EMB_2D_STATE_FOCUSED);
    bool bPaintChanged = bFocused != ptEdit->focused
                      || ptBackground->chOpacity != ptEdit->background.opacity
                      || ptBackground->chRadius != ptEdit->background.radius;
    if(ptEdit->focused)
    {
        bPaintChanged |= ptFocus->tBackgroundColor != ptEdit->focus.background_color
                      || ptFocus->tBorderColor != ptEdit->focus.border_color
                      || ptFocus->tOutlineColor != ptEdit->focus.outline_color
                      || ptFocus->chBorderWidth != ptEdit->focus.border_width
                      || ptFocus->chOutlineWidth != ptEdit->focus.outline_width
                      || ptFocus->chOutlinePadding != ptEdit->focus.outline_padding;
    }
    else
    {
        bPaintChanged |= ptBackground->tColor != ptEdit->background.color
                      || ptBorder->tColor != ptEdit->border.color
                      || ptBorder->chOpacity != ptEdit->border.opacity
                      || ptBorder->chWidth != ptEdit->border.width;
    }

    ptBackground->tColor    = ptEdit->background.color;
    ptBackground->chOpacity = ptEdit->background.opacity;
    ptBackground->chRadius  = ptEdit->background.radius;

    ptBorder->tColor    = ptEdit->border.color;
    ptBorder->chOpacity = ptEdit->border.opacity;
    ptBorder->chWidth   = ptEdit->border.width;

    ptFocus->tBackgroundColor = ptEdit->focus.background_color;
    ptFocus->tBorderColor     = ptEdit->focus.border_color;
    ptFocus->tOutlineColor    = ptEdit->focus.outline_color;
    ptFocus->chBorderWidth    = ptEdit->focus.border_width;
    ptFocus->chOutlineWidth   = ptEdit->focus.outline_width;
    ptFocus->chOutlinePadding = ptEdit->focus.outline_padding;

    if(ptEdit->focused)
    {
        ptClass->u8StateMask |= EMB_2D_STATE_FOCUSED;
    }
    else
    {
        ptClass->u8StateMask &= ~EMB_2D_STATE_FOCUSED;
    }

    /* A focused button's outline is the only paint outside its layout box. */
    uint16_t hwOutline = 0;
    if(ptEdit->focused && ptEdit->focus.outline_width > 0)
    {
        hwOutline = ptEdit->focus.outline_padding + ptEdit->focus.outline_width;
    }

    const emb_2d_widget_style_change_t tChange = {
        .tPosition      = {ptEdit->pos.x, ptEdit->pos.y},
        .tSize          = {ptEdit->size.width, ptEdit->size.height},
        .tAlign         = ptEdit->align,
        .iOffsetX       = ptEdit->offsetx,
        .iOffsetY       = ptEdit->offsety,
        .bVisible       = ptEdit->visible,
        .bPaintChanged  = bPaintChanged,
        .tDrawMargin    = {hwOutline, hwOutline, hwOutline, hwOutline},
    };
    emb_2d_widget_commit_style(ptWidget, &tChange);
}

/*============================ END ===========================================*/
#endif /* EMB_2D_WIDGET_ENABLE_BUTTON */
