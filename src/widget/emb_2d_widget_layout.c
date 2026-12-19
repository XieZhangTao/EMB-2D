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
#include "./widget/emb_2d_widget_layout.h"
#include "./widget/emb_2d_widget.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static emb_2d_size_t emb_2d_widget_resolve_size(emb_2d_widget_t *ptWidget,
                                                emb_2d_size_t    tSize,
                                                bool            *pbSizingModeChanged);
static bool emb_2d_widget_commit_region(emb_2d_widget_class_t *ptClass,
                                        emb_2d_region_t       *ptNewRegion);
static void emb_2d_widget_realign_descendants(emb_2d_widget_class_t *ptRoot);
static emb_2d_widget_class_t *emb_2d_widget_next_in_subtree(emb_2d_widget_class_t *ptRoot,
                                                            emb_2d_widget_class_t *ptCurrent,
                                                            bool                   bEnterChildren);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  show or hide a widget and its whole subtree
 * @param  ptWidget:   widget to show or hide
 * @param  bIsVisible: true to draw the widget, false to skip it and its
 *                     children entirely
 * @note   Toggling marks the widget's area dirty so the next pass repaints
 *         either the widget or what lies underneath it.
 */
void emb_2d_widget_set_visible(emb_2d_widget_t *ptWidget,
                               bool             bIsVisible)
{
    emb_assert(NULL != ptWidget);

    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    if(ptClass->bIsVisible == bIsVisible)
    {
        return;
    }

    ptClass->bIsVisible = bIsVisible;
    emb_2d_widget_invalidate(ptClass, &ptClass->tRegion);
}

/**
 * @brief  resize a widget
 * @param  ptWidget: widget to resize
 * @param  iWidth:   new width in pixels
 * @param  iHeight:  new height in pixels
 */
void emb_2d_widget_set_size(emb_2d_widget_t *ptWidget,
                            emb_2d_value_t   iWidth,
                            emb_2d_value_t   iHeight)
{
    emb_assert(NULL != ptWidget);

    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    bool bSizingModeChanged;
    emb_2d_size_t tSize = emb_2d_widget_resolve_size(ptWidget,
                                                     (emb_2d_size_t){iWidth, iHeight},
                                                     &bSizingModeChanged);

    if(    ptClass->tRegion.tSize.iWidth == tSize.iWidth
        && ptClass->tRegion.tSize.iHeight == tSize.iHeight)
    {
        if(bSizingModeChanged && ptClass->bIsVisible)
        {
            emb_2d_widget_invalidate(ptClass, &ptClass->tRegion);
        }
        return;
    }

    emb_2d_region_t tNewRegion = ptClass->tRegion;
    tNewRegion.tSize = tSize;
    emb_2d_widget_commit_region(ptClass, &tNewRegion);
}

/**
 * @brief  align a widget inside its parent, shifted by an offset
 * @param  ptWidget: widget to align
 * @param  tAlign  : alignment inside the parent (emb_2d_align_t)
 * @param  iOffsetX: x shift applied after the alignment
 * @param  iOffsetY: y shift applied after the alignment
 */
void emb_2d_widget_align(emb_2d_widget_t *ptWidget,
                         emb_2d_align_t   tAlign,
                         emb_2d_value_t   iOffsetX,
                         emb_2d_value_t   iOffsetY)
{
    emb_assert(NULL != ptWidget);

    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;

    if(    ptClass->bIsAligned
        && ptClass->u4Align  == tAlign
        && ptClass->iOffsetX == iOffsetX
        && ptClass->iOffsetY == iOffsetY)
    {
        return;
    }

    ptClass->u4Align    = tAlign & 0x0FU;
    ptClass->iOffsetX   = iOffsetX;
    ptClass->iOffsetY   = iOffsetY;
    ptClass->bIsAligned = true;

    emb_2d_region_t tNewRegion = ptClass->tRegion;
    emb_2d_widget_commit_region(ptClass, &tNewRegion);
}

/**
 * @brief  place a widget at a fixed position in global (screen) coordinates
 * @param  ptWidget: widget to position
 * @param  iX:       x coordinate in global (screen) coordinates
 * @param  iY:       y coordinate in global (screen) coordinates
 */
void emb_2d_widget_set_position(emb_2d_widget_t *ptWidget,
                                emb_2d_value_t   iX,
                                emb_2d_value_t   iY)
{
    emb_assert(NULL != ptWidget);

    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    ptClass->bIsAligned = false;

    if(    ptClass->tRegion.tLocation.iX == iX
        && ptClass->tRegion.tLocation.iY == iY)
    {
        return;
    }

    emb_2d_region_t tNewRegion = ptClass->tRegion;
    tNewRegion.tLocation.iX = iX;
    tNewRegion.tLocation.iY = iY;

    if(NULL != ptClass->ptParent)
    {
        emb_2d_region_clamp(&tNewRegion, &ptClass->ptParent->tRegion);
    }
    emb_2d_widget_commit_region(ptClass, &tNewRegion);
}

/**
 * @brief  apply position, size and alignment in a single pass
 * @param  ptWidget:  widget to place
 * @param  tPosition: fixed position in global (screen) coordinates
 * @param  tSize:     new width and height
 * @param  tAlign:    alignment inside the parent
 * @param  iOffsetX:  x shift applied after the alignment
 * @param  iOffsetY:  y shift applied after the alignment
 * @return true when the resolved region changed (it is already marked dirty)
 * @note   Values equal to the current state are ignored, so the caller may pass
 *         a full snapshot. Only one commit_region() runs, which marks the old
 *         and the new rectangle once each instead of once per setter.
 */
bool emb_2d_widget_apply_layout(emb_2d_widget_t   *ptWidget,
                                emb_2d_location_t  tPosition,
                                emb_2d_size_t      tSize,
                                emb_2d_align_t     tAlign,
                                emb_2d_value_t     iOffsetX,
                                emb_2d_value_t     iOffsetY)
{
    emb_assert(NULL != ptWidget);

    emb_2d_widget_class_t *ptClass  = &ptWidget->tWidgetClass;
    emb_2d_region_t       *ptRegion = &ptClass->tRegion;

    bool bSizingModeChanged;
    tSize = emb_2d_widget_resolve_size(ptWidget, tSize, &bSizingModeChanged);

    bool bAlignmentChanged =    ((uint32_t)tAlign != ptClass->u4Align)
                             || (iOffsetX != ptClass->iOffsetX)
                             || (iOffsetY != ptClass->iOffsetY);
    bool bPositionChanged  =    (tPosition.iX != ptRegion->tLocation.iX)
                             || (tPosition.iY != ptRegion->tLocation.iY);
    bool bSizeChanged      =    (tSize.iWidth  != ptRegion->tSize.iWidth)
                             || (tSize.iHeight != ptRegion->tSize.iHeight);

    if(!bAlignmentChanged && !bPositionChanged && !bSizeChanged)
    {
        if(bSizingModeChanged && ptClass->bIsVisible)
        {
            emb_2d_widget_invalidate(ptClass, ptRegion);
        }
        return false;
    }

    emb_2d_region_t tNewRegion = *ptRegion;
    tNewRegion.tSize = tSize;

    /* A size-only change keeps the widget aligned the way it already was; an
       explicit position change makes it fixed; an explicit alignment wins. */
    if(bAlignmentChanged || (ptClass->bIsAligned && !bPositionChanged))
    {
        ptClass->u4Align    = (uint32_t)tAlign & 0x0FU;
        ptClass->iOffsetX   = iOffsetX;
        ptClass->iOffsetY   = iOffsetY;
        ptClass->bIsAligned = true;
    }
    else
    {
        ptClass->bIsAligned  = false;
        tNewRegion.tLocation = tPosition;

        if(NULL != ptClass->ptParent)
        {
            emb_2d_region_clamp(&tNewRegion, &ptClass->ptParent->tRegion);
        }
    }

    bool bRegionChanged = emb_2d_widget_commit_region(ptClass, &tNewRegion);
    if(!bRegionChanged && bSizingModeChanged && ptClass->bIsVisible)
    {
        emb_2d_widget_invalidate(ptClass, ptRegion);
    }
    return bRegionChanged;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  resolve requested dimensions before applying widget layout
 * @param  ptWidget:            widget receiving the requested size
 * @param  tSize:               requested dimensions
 * @param  pbSizingModeChanged: whether an axis switched between auto and fixed
 * @return width and height in pixels
 * @note   A zero dimension follows the label's text bounds or the image size.
 */
static emb_2d_size_t emb_2d_widget_resolve_size(emb_2d_widget_t *ptWidget,
                                                emb_2d_size_t    tSize,
                                                bool            *pbSizingModeChanged)
{
    *pbSizingModeChanged = false;
#if EMB_2D_WIDGET_ENABLE_LABEL || EMB_2D_WIDGET_ENABLE_IMAGE
    emb_2d_size_t *ptRequestedSize;
    emb_2d_size_t tAutoSize = {0};

    switch(ptWidget->tWidgetClass.u8WidgetType)
    {
#if EMB_2D_WIDGET_ENABLE_LABEL
    case EMB_2D_LABEL:
        ptRequestedSize = &ptWidget->tLabel.tRequestedSize;
        *pbSizingModeChanged = (0 == ptRequestedSize->iWidth) != (0 == tSize.iWidth)
                            || (0 == ptRequestedSize->iHeight) != (0 == tSize.iHeight);
        if(*pbSizingModeChanged)
        {
            emb_2d_label_update_metrics(&ptWidget->tLabel, tSize);
        }
        tAutoSize = ptWidget->tLabel.tTextSize;
        break;
#endif
#if EMB_2D_WIDGET_ENABLE_IMAGE
    case EMB_2D_IMAGE:
        ptRequestedSize = &ptWidget->tImage.tRequestedSize;
        if(NULL != ptWidget->tImage.ptImage)
        {
            tAutoSize = ptWidget->tImage.ptImage->tSize;
        }
        break;
#endif
    default:
        return tSize;
    }

    *ptRequestedSize = tSize;
    if(0 == tSize.iWidth)
    {
        tSize.iWidth = tAutoSize.iWidth;
    }
    if(0 == tSize.iHeight)
    {
        tSize.iHeight = tAutoSize.iHeight;
    }
#else
    (void)ptWidget;
#endif
    return tSize;
}

/**
 * @brief  compute where an aligned widget belongs and write it into a region
 * @param  ptClass:  the widget whose alignment settings (u4Align, iOffsetX,
 *                   iOffsetY) are applied; the widget itself is not modified
 * @param  ptRegion: in/out: its size is the widget's size to align; its
 *                   location is overwritten with the aligned location
 * @return true  if ptRegion's location was updated;
 *         false if ptRegion was left untouched, because the widget uses a
 *               fixed position (not aligned), or is a detached root
 * @note   The widget is aligned inside its parent's tRegion; a display root
 *         is aligned inside the screen (0, 0, w, h).
 */
static bool emb_2d_widget_apply_alignment(emb_2d_widget_class_t *ptClass,
                                          emb_2d_region_t       *ptRegion)
{
    if(!ptClass->bIsAligned)
    {
        return false;
    }

    emb_2d_region_t tReference;
    if(NULL != ptClass->ptParent)
    {
        tReference = ptClass->ptParent->tRegion;
    }
    else
    {
        emb_2d_widget_context_t *ptContext = ptClass->ptContext;
        if(NULL == ptContext || NULL == ptContext->ptScreenPixels)
        {
            return false;
        }

        emb_2d_region_init(&tReference,
                           0,
                           0,
                           ptContext->ptScreenPixels->iWidth,
                           ptContext->ptScreenPixels->iHeight);
    }

    emb_2d_position_align_region(ptRegion,
                                 &tReference,
                                 (emb_2d_align_t)ptClass->u4Align,
                                 ptClass->iOffsetX,
                                 ptClass->iOffsetY);
    return true;
}

/**
 * @brief  resolve and commit a widget's region, then update aligned descendants
 * @param  ptClass:     the widget to update
 * @param  ptNewRegion: requested region; its location is resolved internally
 *                      when the widget is aligned
 * @note   If the resolved region changes, non-empty old and new rectangles are
 *         marked dirty, the new region is committed, and aligned descendants
 *         are repositioned.
 * @return true when the resolved region changed
 */
static bool emb_2d_widget_commit_region(emb_2d_widget_class_t *ptClass,
                                        emb_2d_region_t       *ptNewRegion)
{
    emb_2d_region_t tOldRegion = ptClass->tRegion;
    emb_2d_region_t tNewRegion = *ptNewRegion;
    emb_2d_widget_apply_alignment(ptClass, &tNewRegion);

    bool bIsChanged =    tOldRegion.tLocation.iX  != tNewRegion.tLocation.iX
                      || tOldRegion.tLocation.iY  != tNewRegion.tLocation.iY
                      || tOldRegion.tSize.iWidth  != tNewRegion.tSize.iWidth
                      || tOldRegion.tSize.iHeight != tNewRegion.tSize.iHeight;

    if(!bIsChanged)
    {
        return false;
    }

    emb_2d_widget_invalidate(ptClass, &tOldRegion);
    emb_2d_widget_invalidate(ptClass, &tNewRegion);
    ptClass->tRegion = tNewRegion;
    emb_2d_widget_realign_descendants(ptClass);
    return true;
}

/**
 * @brief  re-align descendants after the root widget's region changes
 * @param  ptRoot: widget whose tRegion is already updated
 *
 * Iterative pre-order walk over the tree links (no recursion, no stack), like
 * emb_2d_widget_delete(). A descendant that does not move is not entered: its
 * own children depend only on its rectangle, which did not change. A fixed
 * (not aligned) descendant therefore also keeps its whole subtree in place.
 *
 * A descendant that moves is marked for a full redraw. Its children are
 * visited only when their parent moves, because their layout depends on the
 * parent's region.
 */
static void emb_2d_widget_realign_descendants(emb_2d_widget_class_t *ptRoot)
{
    emb_2d_widget_class_t *ptCurrent = emb_2d_widget_next_in_subtree(ptRoot, ptRoot, true);

    while(NULL != ptCurrent)
    {
        /* Where the descendant belongs now. Only an aligned widget has a
           computed location; a fixed one is never moved by its ancestors. */
        emb_2d_region_t tNewRegion = ptCurrent->tRegion;
        bool bMoved =    emb_2d_widget_apply_alignment(ptCurrent, &tNewRegion)
                      && (    tNewRegion.tLocation.iX != ptCurrent->tRegion.tLocation.iX
                           || tNewRegion.tLocation.iY != ptCurrent->tRegion.tLocation.iY);

        if(bMoved)
        {
            ptCurrent->tRegion.tLocation = tNewRegion.tLocation;
        }

        /* Only a descendant that moved has children that may have to follow. */
        ptCurrent = emb_2d_widget_next_in_subtree(ptRoot, ptCurrent, bMoved);
    }
}

/**
 * @brief  step to the next widget of a subtree in pre-order
 * @param  ptRoot:         root of the subtree; it is never returned
 * @param  ptCurrent:      the widget visited last (ptRoot to start the walk)
 * @param  bEnterChildren: false to skip the children of ptCurrent
 * @return the next widget, or NULL when the whole subtree has been visited
 */
static emb_2d_widget_class_t *emb_2d_widget_next_in_subtree(emb_2d_widget_class_t *ptRoot,
                                                            emb_2d_widget_class_t *ptCurrent,
                                                            bool                   bEnterChildren)
{
    if(bEnterChildren && !emb_list_is_empty(&ptCurrent->tChildrenList))
    {
        return list_entry(ptCurrent->tChildrenList.ptNext,
                          emb_2d_widget_class_t,
                          tTreeNode);
    }

    /* Climb until a widget has a next sibling or the root is reached. */
    while(ptCurrent != ptRoot)
    {
        emb_list_t *ptNextNode = ptCurrent->tTreeNode.ptNext;

        if(ptNextNode != &ptCurrent->ptParent->tChildrenList)
        {
            return list_entry(ptNextNode, emb_2d_widget_class_t, tTreeNode);
        }
        ptCurrent = ptCurrent->ptParent;
    }

    return NULL;
}

/*============================ END ===========================================*/
