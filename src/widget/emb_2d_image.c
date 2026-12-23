/****************************************************************************
*  Copyright 2025 xzt (Email:genuine2001@163.com)                             *
*                                                                           *
*  Licensed under the Apache License, Version 2.0 (the "License");            *
*  you may not use this file except in compliance with the License.         *
*  You may obtain a copy of the License at                                   *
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
#include "./widget/emb_2d_image.h"
#include "./widget/emb_2d_widget_private.h"
#include "./draw/emb_2d_draw_image.h"

#if EMB_2D_WIDGET_ENABLE_IMAGE
/*============================ PROTOTYPES ====================================*/
static bool emb_2d_image_resolve_size(emb_2d_widget_t *ptWidget,
                                      emb_2d_size_t   *ptSize);
static void emb_2d_image_draw(emb_2d_widget_t *ptWidget,
                              emb_2d_surface_t *ptSurface);
static void emb_2d_image_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit);
static void emb_2d_image_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit);

/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t s_tImageVtable = {
    .pfnResolveSize     = emb_2d_image_resolve_size,
    .pfnDraw            = emb_2d_image_draw,
    .pfnStyleEditBegin  = emb_2d_image_style_edit_begin,
    .pfnStyleEditCommit = emb_2d_image_style_edit_commit,
};

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  register the image widget type and its vtable
 */
void emb_2d_widget_register_image(void)
{
    emb_2d_widget_register_type(EMB_2D_IMAGE, &s_tImageVtable);
}

/**
 * @brief  allocate an empty image widget with full opacity and top-left alignment
 * @param  ptParent: parent widget, or NULL for a detached widget
 * @return new widget slot, or NULL when the pool is exhausted
 */
emb_2d_widget_t *emb_2d_image_create(emb_2d_widget_t *ptParent)
{
    emb_2d_widget_t *ptWidget = emb_2d_widget_allocate(EMB_2D_IMAGE, ptParent);
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_image_t *ptImage = (emb_2d_image_t *)ptWidget;
    ptImage->tWidgetClass.u10Reserved = 0;

    /* --- style ------------------------------------------------------------- */
    ptImage->tImage = (emb_2d_style_image_dsc_t){
        .chOpacity = 255,
        .chAlign   = EMB_2D_ALIGN_TOP_LEFT,
    };

    /* --- unique ------------------------------------------------------------ */
    ptImage->ptImage        = NULL;
    ptImage->ptMask         = NULL;
    ptImage->tRequestedSize = (emb_2d_size_t){0};

    return ptWidget;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  fill zero dimensions from the source image when available
 * @param  ptWidget: image widget that stores the original size request
 * @param  ptSize:   requested size, updated in place for each zero dimension
 * @return true if either dimension switched between automatic and fixed sizing
 */
static bool emb_2d_image_resolve_size(emb_2d_widget_t *ptWidget,
                                      emb_2d_size_t   *ptSize)
{
    emb_2d_image_t *ptImage = &ptWidget->tImage;
    bool bModeChanged = (0 == ptImage->tRequestedSize.iWidth) != (0 == ptSize->iWidth)
                     || (0 == ptImage->tRequestedSize.iHeight) != (0 == ptSize->iHeight);
    ptImage->tRequestedSize = *ptSize;
    if(NULL != ptImage->ptImage)
    {
        if(0 == ptSize->iWidth)
        {
            ptSize->iWidth = ptImage->ptImage->tSize.iWidth;
        }
        if(0 == ptSize->iHeight)
        {
            ptSize->iHeight = ptImage->ptImage->tSize.iHeight;
        }
    }
    return bModeChanged;
}

/**
 * @brief  compute the image's paint region in global coordinates
 * @param  ptWidget: image widget whose source, size and alignment are used
 * @param  ptPaint:  receives the image origin and the size clipped to the widget
 * @return true when the computed region can be painted
 * @note   This region is used for drawing and dirty tracking before screen clipping.
 */
static bool emb_2d_image_get_paint_region(const emb_2d_image_t  *ptWidget,
                                                emb_2d_region_t *ptPaint)
{
    const emb_2d_image_dsc_t *ptImage  = ptWidget->ptImage;
    const emb_2d_region_t    *ptRegion = &ptWidget->tWidgetClass.tRegion;
    if(    NULL == ptImage 
        || NULL == ptImage->pvData 
        || 0    == ptWidget->tImage.chOpacity)
    {
        return false;
    }

    ptPaint->tSize.iWidth  = MIN(ptImage->tSize.iWidth, ptRegion->tSize.iWidth);
    ptPaint->tSize.iHeight = MIN(ptImage->tSize.iHeight, ptRegion->tSize.iHeight);

    ptPaint->tLocation = ptRegion->tLocation;
    if(    EMB_2D_ALIGN_TOP_LEFT != ptWidget->tImage.chAlign
        && (    ptPaint->tSize.iWidth  != ptRegion->tSize.iWidth
             || ptPaint->tSize.iHeight != ptRegion->tSize.iHeight))
    {
        emb_2d_position_align_region(ptPaint, ptRegion, ptWidget->tImage.chAlign, 0, 0);
    }

    /* Alignment within the widget only moves right/down, so a lower value wrapped. */
    return ptPaint->tLocation.iX >= ptRegion->tLocation.iX
        && ptPaint->tLocation.iY >= ptRegion->tLocation.iY;
}

/**
 * @brief  draw the widget's image into the destination surface
 * @param  ptWidget:  image widget to draw
 * @param  ptSurface: destination surface in global coordinates
 * @note   If the widget crops the image, a temporary surface view clips the
 *         drawing area and keeps the original buffer stride.
 */
static void emb_2d_image_draw(emb_2d_widget_t *ptWidget,
                              emb_2d_surface_t *ptSurface)
{
    const emb_2d_image_t           *ptImageWidget = (const emb_2d_image_t *)ptWidget;
    const emb_2d_image_dsc_t       *ptImage = ptImageWidget->ptImage;
    const emb_2d_style_image_dsc_t *ptStyle = &ptImageWidget->tImage;

    emb_2d_region_t tPaint;
    if(!emb_2d_image_get_paint_region(ptImageWidget, &tPaint))
    {
        return;
    }

    const emb_2d_draw_image_dsc_t tDsc = {
        .ptMask    = ptImageWidget->ptMask,
        .tColor    = ptStyle->tColor,
        .chOpacity = ptStyle->chOpacity,
    };

    emb_2d_surface_t tImageSurface;
    if(    tPaint.tSize.iWidth  != ptImage->tSize.iWidth
        || tPaint.tSize.iHeight != ptImage->tSize.iHeight)
    {
        if(!emb_2d_surface_clip(ptSurface, &tPaint, &tImageSurface))
        {
            return;
        }
        ptSurface = &tImageSurface;
    }

    emb_2d_draw_image(ptSurface, ptImage, tPaint.tLocation, &tDsc);
}

/**
 * @brief  copy the current layout, visibility and image style into the edit buffer
 * @param  ptWidget: image widget whose values are being edited
 * @param  pEdit:    destination emb_2d_image_style_edit_t buffer
 * @note   Copy the requested size to preserve automatic sizing on each axis.
 */
static void emb_2d_image_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit)
{
    const emb_2d_image_t *ptImageWidget = (const emb_2d_image_t *)ptWidget;
    const emb_2d_widget_class_t *ptClass = &ptImageWidget->tWidgetClass;
    emb_2d_image_style_edit_t *ptEdit = pEdit;

    *ptEdit = (emb_2d_image_style_edit_t){
        .pos        = {ptClass->tRegion.tLocation.iX, ptClass->tRegion.tLocation.iY},
        .size       = {ptImageWidget->tRequestedSize.iWidth, ptImageWidget->tRequestedSize.iHeight},
        .align      = (emb_2d_align_t)ptClass->u4Align,
        .offsetx    = ptClass->iOffsetX,
        .offsety    = ptClass->iOffsetY,
        .visible    = ptClass->bIsVisible,

        .image      = ptImageWidget->ptImage,
        .mask       = ptImageWidget->ptMask,

        .color      = ptImageWidget->tImage.tColor,
        .opacity    = ptImageWidget->tImage.chOpacity,
        .imageAlign = ptImageWidget->tImage.chAlign,
    };
}

/**
 * @brief  apply the edited layout, visibility, image and style
 * @param  ptWidget: image widget receiving the updated values
 * @param  pEdit:    source emb_2d_image_style_edit_t buffer
 * @note   Layout and visibility changes mark their own dirty regions. Paint
 *         changes mark the previous and current image regions as needed.
 */
static void emb_2d_image_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit)
{
    const emb_2d_image_style_edit_t *ptEdit = pEdit;
    emb_2d_image_t *ptImageWidget = (emb_2d_image_t *)ptWidget;
    emb_2d_widget_class_t *ptClass = &ptImageWidget->tWidgetClass;

    /* A1..A8 images are painted in tColor, so only a color change repaints
       them; color formats are instead combined with the optional mask. */
    bool bCoverage = NULL != ptEdit->image && ptEdit->image->chFormat <= EMB_2D_IMAGE_A8;
    bool bPaintChanged = ptImageWidget->ptImage != ptEdit->image
                      || ptImageWidget->tImage.chOpacity != ptEdit->opacity
                      || (bCoverage ? ptImageWidget->tImage.tColor != ptEdit->color
                                    : ptImageWidget->ptMask != ptEdit->mask);
    bool bAlignChanged = ptImageWidget->tImage.chAlign != ptEdit->imageAlign;

    /* The old paint region is measured while the old image and style are
       still stored in the widget. */
    emb_2d_region_t tOldPaint;
    bool bTrackPaint = (bPaintChanged || bAlignChanged) && ptClass->bIsVisible && ptEdit->visible;
    bool bOldPaint = bTrackPaint && emb_2d_image_get_paint_region(ptImageWidget, &tOldPaint);

    ptImageWidget->ptImage = ptEdit->image;
    ptImageWidget->ptMask  = ptEdit->mask;
    ptImageWidget->tImage  = (emb_2d_style_image_dsc_t){
        .tColor    = ptEdit->color,
        .chOpacity = ptEdit->opacity,
        .chAlign   = ptEdit->imageAlign,
    };

    const emb_2d_widget_style_change_t tChange = {
        .tPosition      = {ptEdit->pos.x, ptEdit->pos.y},
        .tSize          = {ptEdit->size.width, ptEdit->size.height},
        .tAlign         = ptEdit->align,
        .iOffsetX       = ptEdit->offsetx,
        .iOffsetY       = ptEdit->offsety,
        .bVisible       = ptEdit->visible,
    };
    if(!emb_2d_widget_commit_style(ptWidget, &tChange))
    {
        return;
    }

    if(bTrackPaint)
    {
        emb_2d_region_t tNewPaint;
        bool bNewPaint = emb_2d_image_get_paint_region(ptImageWidget, &tNewPaint);

        /* Same placement and only style fields that do not repaint the image:
           nothing on screen changes. */
        if(    !bPaintChanged
            && bOldPaint
            && bNewPaint
            && tOldPaint.tLocation.iX == tNewPaint.tLocation.iX
            && tOldPaint.tLocation.iY == tNewPaint.tLocation.iY)
        {
            return;
        }

        /* Old pixels not covered by the new region must be repainted. */
        if(    bOldPaint
            && (!bNewPaint || !emb_2d_region_contains(&tNewPaint, &tOldPaint)))
        {
            emb_2d_widget_invalidate_region(ptClass, &tOldPaint);
            if(!bNewPaint || emb_2d_region_contains(&tOldPaint, &tNewPaint))
            {
                return;
            }
        }

        if(bNewPaint)
        {
            emb_2d_widget_invalidate_region(ptClass, &tNewPaint);
        }
    }
}

/*============================ END ===========================================*/
#endif /* EMB_2D_WIDGET_ENABLE_IMAGE */
