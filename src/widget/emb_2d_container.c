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
#include "./widget/emb_2d_container.h"
#include "./widget/emb_2d_widget_layout.h"
#include "./draw/emb_2d_draw_rect.h"

#if EMB_2D_WIDGET_ENABLE_CONTAINER
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ PROTOTYPES ====================================*/
static void emb_2d_container_destruct(emb_2d_widget_t  *ptWidget);
static void emb_2d_container_draw    (emb_2d_widget_t  *ptWidget,
                                      emb_2d_surface_t *ptSurface);
static void emb_2d_container_style_edit_begin (emb_2d_widget_t *ptWidget, void *pEdit);
static void emb_2d_container_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit);

/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t s_tContainerVtable = {
    .pfnDestruct        = emb_2d_container_destruct,
    .pfnDraw            = emb_2d_container_draw,
    .pfnStyleEditBegin  = emb_2d_container_style_edit_begin,
    .pfnStyleEditCommit = emb_2d_container_style_edit_commit,
};

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  register the container widget type and its vtable
 */
void emb_2d_widget_container_init(void)
{
    emb_2d_widget_register_type(EMB_2D_CONTAINER, &s_tContainerVtable);
}

/**
 * @brief  allocate and initialize a container widget
 * @param  ptParent: parent widget, or NULL for a detached root widget. A
 *                   detached widget joins a display only after the caller
 *                   installs it as the display root or mounts it with
 *                   emb_2d_widget_attach_to_root().
 * @return pointer to the new widget's emb_2d_widget_t, or NULL if pool exhausted
 */
emb_2d_widget_t *emb_2d_container_create(emb_2d_widget_t *ptParent)
{
    emb_2d_widget_t *ptWidget = emb_2d_widget_t_acquire();
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_container_t *ptContainer = (emb_2d_container_t *)ptWidget;
    emb_2d_widget_class_init(ptWidget, EMB_2D_CONTAINER, ptParent);

    /* --- style ------------------------------------------------------------- */
    ptContainer->tBackground = (emb_2d_style_background_dsc_t){0};
    ptContainer->tBorder     = (emb_2d_style_border_dsc_t){0};
    ptContainer->tScroll     = (emb_2d_style_scrollbar_dsc_t){0};

    return ptWidget;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  release the container widget slot back to the pool
 * @param  ptWidget: container widget being destroyed
 */
static void emb_2d_container_destruct(emb_2d_widget_t *ptWidget)
{
    emb_2d_widget_t_release(ptWidget);
}

/**
 * @brief  draw the container's background and border into a surface
 * @param  ptWidget:  container widget to draw
 * @param  ptSurface: destination surface
 * @note   Children are drawn separately by the widget-tree traversal.
 */
static void emb_2d_container_draw(emb_2d_widget_t  *ptWidget,
                                  emb_2d_surface_t *ptSurface)
{
    const emb_2d_container_t *ptContainer = (const emb_2d_container_t *)ptWidget;
    const emb_2d_style_background_dsc_t *ptBackground = &ptContainer->tBackground;
    const emb_2d_style_border_dsc_t     *ptBorder     = &ptContainer->tBorder;

    if(    0 == ptBackground->chOpacity
        && (0 == ptBorder->chOpacity || 0 == ptBorder->chWidth))
    {
        return;
    }

    const emb_2d_draw_rect_dsc_t tRectDsc = {
        .tFillColor      = ptBackground->tColor,
        .chFillOpacity   = ptBackground->chOpacity,
        .chRadius        = ptBackground->chRadius,
        .tBorderColor    = ptBorder->tColor,
        .chBorderOpacity = ptBorder->chOpacity,
        .chBorderWidth   = ptBorder->chWidth,
    };

    emb_2d_draw_rect(ptSurface, &ptContainer->tWidgetClass.tRegion, &tRectDsc);
}

/**
 * @brief  copy the container's layout, visibility and styles into the edit buffer
 * @param  ptWidget: container widget whose values are being edited
 * @param  pEdit:    destination emb_2d_container_style_edit_t buffer
 * @note   Every member starts at its current value, so the caller only has to
 *         write the ones it wants to change.
 */
static void emb_2d_container_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit)
{
    emb_2d_container_style_edit_t *ptEdit = pEdit;
    const emb_2d_container_t *ptContainer = (const emb_2d_container_t *)ptWidget;
    const emb_2d_widget_class_t *ptClass = &ptContainer->tWidgetClass;

    ptEdit->pos.x       = ptClass->tRegion.tLocation.iX;
    ptEdit->pos.y       = ptClass->tRegion.tLocation.iY;
    ptEdit->size.width  = ptClass->tRegion.tSize.iWidth;
    ptEdit->size.height = ptClass->tRegion.tSize.iHeight;
    ptEdit->align       = (emb_2d_align_t)ptClass->u4Align;
    ptEdit->offsetx     = ptClass->iOffsetX;
    ptEdit->offsety     = ptClass->iOffsetY;
    ptEdit->visible     = ptClass->bIsVisible;

    ptEdit->background.color   = ptContainer->tBackground.tColor;
    ptEdit->background.opacity = ptContainer->tBackground.chOpacity;
    ptEdit->background.radius  = ptContainer->tBackground.chRadius;

    ptEdit->border.color   = ptContainer->tBorder.tColor;
    ptEdit->border.opacity = ptContainer->tBorder.chOpacity;
    ptEdit->border.width   = ptContainer->tBorder.chWidth;

    ptEdit->scroll.backgroundColor = ptContainer->tScroll.tBackgroundColor;
    ptEdit->scroll.indicatorColor  = ptContainer->tScroll.tIndicatorColor;
    ptEdit->scroll.opacity         = ptContainer->tScroll.chOpacity;
    ptEdit->scroll.radius          = ptContainer->tScroll.chRadius;
    ptEdit->scroll.align           = ptContainer->tScroll.chAlign;
}

/**
 * @brief  apply the edited layout, visibility and styles, marking what changed
 * @param  ptWidget: container widget receiving the values
 * @param  pEdit:    source emb_2d_container_style_edit_t buffer
 * @note   The whole layout snapshot goes through emb_2d_widget_apply_layout(),
 *         so the old and the new rectangle are marked dirty once instead of
 *         once per setter; a widget that was aligned keeps its alignment when
 *         only its size changes.
 * @note   Whatever the layout pass already marked dirty is not marked a second
 *         time: a moved widget covers its styles, and a visibility toggle covers
 *         the deposit it leaves behind. In the remaining cases a style change
 *         marks the entire container region dirty.
 */
static void emb_2d_container_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit)
{
    const emb_2d_container_style_edit_t *ptEdit = pEdit;
    emb_2d_container_t *ptContainer = (emb_2d_container_t *)ptWidget;
    emb_2d_widget_class_t *ptClass = &ptContainer->tWidgetClass;
    emb_2d_style_background_dsc_t *ptBackground = &ptContainer->tBackground;
    emb_2d_style_border_dsc_t     *ptBorder     = &ptContainer->tBorder;
    emb_2d_style_scrollbar_dsc_t  *ptScroll     = &ptContainer->tScroll;
    const emb_2d_location_t tPosition = {ptEdit->pos.x, ptEdit->pos.y};
    const emb_2d_size_t     tSize     = {ptEdit->size.width, ptEdit->size.height};

    /* --- layout and visibility --------------------------------------------- */
    bool bLayoutChanged = emb_2d_widget_apply_layout(ptWidget,
                                                     tPosition,
                                                     tSize,
                                                     ptEdit->align,
                                                     ptEdit->offsetx,
                                                     ptEdit->offsety);

    bool bVisibleChanged = ptClass->bIsVisible != ptEdit->visible;
    if(bLayoutChanged)
    {
        ptClass->bIsVisible = ptEdit->visible;
    }
    else if(bVisibleChanged)
    {
        emb_2d_widget_set_visible(ptWidget, ptEdit->visible);
    }

    /* --- style ------------------------------------------------------------- */
    bool bPaintChanged = ptBackground->tColor != ptEdit->background.color
                      || ptBackground->chOpacity != ptEdit->background.opacity
                      || ptBackground->chRadius != ptEdit->background.radius
                      || ptBorder->tColor != ptEdit->border.color
                      || ptBorder->chOpacity != ptEdit->border.opacity
                      || ptBorder->chWidth != ptEdit->border.width
                      || ptScroll->tBackgroundColor != ptEdit->scroll.backgroundColor
                      || ptScroll->tIndicatorColor != ptEdit->scroll.indicatorColor
                      || ptScroll->chOpacity != ptEdit->scroll.opacity
                      || ptScroll->chRadius != ptEdit->scroll.radius
                      || ptScroll->chAlign != ptEdit->scroll.align;

    const emb_2d_region_t *ptRegion = &ptClass->tRegion;
    if(    !bLayoutChanged
        && !bVisibleChanged
        && bPaintChanged
        && ptRegion->tSize.iWidth > 0 && ptRegion->tSize.iHeight > 0)
    {
        emb_2d_widget_invalidate(ptClass, ptRegion);
    }

    ptBackground->tColor    = ptEdit->background.color;
    ptBackground->chOpacity = ptEdit->background.opacity;
    ptBackground->chRadius  = ptEdit->background.radius;

    ptBorder->tColor    = ptEdit->border.color;
    ptBorder->chOpacity = ptEdit->border.opacity;
    ptBorder->chWidth   = ptEdit->border.width;

    ptScroll->tBackgroundColor = ptEdit->scroll.backgroundColor;
    ptScroll->tIndicatorColor  = ptEdit->scroll.indicatorColor;
    ptScroll->chOpacity        = ptEdit->scroll.opacity;
    ptScroll->chRadius         = ptEdit->scroll.radius;
    ptScroll->chAlign          = ptEdit->scroll.align;
}

/*============================ END ===========================================*/
#endif /* EMB_2D_WIDGET_ENABLE_CONTAINER */
