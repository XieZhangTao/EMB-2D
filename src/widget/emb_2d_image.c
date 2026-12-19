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
#include "./widget/emb_2d_widget_layout.h"
#include "./draw/emb_2d_draw_image.h"

#if EMB_2D_WIDGET_ENABLE_IMAGE
/*============================ PROTOTYPES ====================================*/
static void emb_2d_image_destruct(emb_2d_widget_t *ptWidget);
static void emb_2d_image_draw(emb_2d_widget_t *ptWidget, emb_2d_surface_t *ptSurface);
static void emb_2d_image_style_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit);
static void emb_2d_image_style_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit);

/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t s_tImageVtable = {
    .pfnDestruct        = emb_2d_image_destruct,
    .pfnDraw            = emb_2d_image_draw,
    .pfnStyleEditBegin  = emb_2d_image_style_edit_begin,
    .pfnStyleEditCommit = emb_2d_image_style_edit_commit,
};

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  register the image widget type and its vtable
 */
void emb_2d_widget_image_init(void)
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
    emb_2d_widget_t *ptWidget = emb_2d_widget_t_acquire();
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_image_t *ptImage = (emb_2d_image_t *)ptWidget;
    emb_2d_widget_class_init(ptWidget, EMB_2D_IMAGE, ptParent);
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
 * @brief  return the image widget slot to the pool
 * @param  ptWidget: image widget being destroyed
 * @note   The caller retains ownership of the image and mask resources.
 */
static void emb_2d_image_destruct(emb_2d_widget_t *ptWidget)
{
    emb_2d_widget_t_release(ptWidget);
}

/**
 * @brief  compute the image's paint region in global coordinates
 * @param  ptWidget: image widget whose source, size and alignment are used
 * @param  ptPaint:  receives the image origin and the size clipped to the widget
 * @return true when the computed region can be painted
 * @note   This region is used for drawing and dirty tracking before screen clipping.
 */
static bool emb_2d_image_paint_region(const emb_2d_image_t *ptWidget, emb_2d_region_t *ptPaint)
{
    const emb_2d_image_dsc_t *ptImage  = ptWidget->ptImage;
    const emb_2d_region_t    *ptRegion = &ptWidget->tWidgetClass.tRegion;
    if(NULL == ptImage || NULL == ptImage->pvData || 0 == ptWidget->tImage.chOpacity)
    {
        return false;
    }

    ptPaint->tSize.iWidth  = MIN(ptImage->tSize.iWidth, ptRegion->tSize.iWidth);
    ptPaint->tSize.iHeight = MIN(ptImage->tSize.iHeight, ptRegion->tSize.iHeight);

    if(ptPaint->tSize.iWidth <= 0 || ptPaint->tSize.iHeight <= 0)
    {
        return false;
    }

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
static void emb_2d_image_draw(emb_2d_widget_t *ptWidget, emb_2d_surface_t *ptSurface)
{
    const emb_2d_image_t            *ptImageWidget = (const emb_2d_image_t *)ptWidget;
    const emb_2d_image_dsc_t        *ptImage = ptImageWidget->ptImage;
    const emb_2d_style_image_dsc_t  *ptStyle = &ptImageWidget->tImage;

    emb_2d_region_t tPaint;
    if(!emb_2d_image_paint_region(ptImageWidget, &tPaint))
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
        emb_2d_region_t tClip;
        if(!emb_2d_region_intersect_get(&tPaint, &ptSurface->tBounds, &tClip))
        {
            return;
        }

        tImageSurface = (emb_2d_surface_t){
            .ptBuffer = emb_2d_surface_get_row_ptr(ptSurface, tClip.tLocation.iY)
                      + (tClip.tLocation.iX - ptSurface->tBounds.tLocation.iX),
            .tBounds  = tClip,
            .hwStride = emb_2d_surface_get_stride(ptSurface),
        };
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
    const emb_2d_location_t tPosition = {ptEdit->pos.x, ptEdit->pos.y};
    const emb_2d_size_t     tSize     = {ptEdit->size.width, ptEdit->size.height};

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
    bool bOldPaint = bTrackPaint && emb_2d_image_paint_region(ptImageWidget, &tOldPaint);

    ptImageWidget->ptImage = ptEdit->image;
    ptImageWidget->ptMask  = ptEdit->mask;
    ptImageWidget->tImage  = (emb_2d_style_image_dsc_t){
        .tColor    = ptEdit->color,
        .chOpacity = ptEdit->opacity,
        .chAlign   = ptEdit->imageAlign,
    };

    bool bLayoutChanged = emb_2d_widget_apply_layout(ptWidget,
                                                     tPosition,
                                                     tSize,
                                                     ptEdit->align,
                                                     ptEdit->offsetx,
                                                     ptEdit->offsety);
    if(bLayoutChanged)
    {
        ptClass->bIsVisible = ptEdit->visible;
    }
    else if(ptClass->bIsVisible != ptEdit->visible)
    {
        emb_2d_widget_set_visible(ptWidget, ptEdit->visible);
    }
    else if(bTrackPaint)
    {
        emb_2d_region_t tNewPaint;
        bool bNewPaint = emb_2d_image_paint_region(ptImageWidget, &tNewPaint);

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
            && (!bNewPaint || !emb_2d_region_is_containing(&tNewPaint, &tOldPaint)))
        {
            emb_2d_widget_invalidate(ptClass, &tOldPaint);
            if(!bNewPaint || emb_2d_region_is_containing(&tOldPaint, &tNewPaint))
            {
                return;
            }
        }

        if(bNewPaint)
        {
            emb_2d_widget_invalidate(ptClass, &tNewPaint);
        }
    }
}

/*============================ END ===========================================*/
#endif /* EMB_2D_WIDGET_ENABLE_IMAGE */
