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
#include "./layout/emb_2d_widget_layout.h"
#include "./widget/emb_2d_widget_private.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static bool emb_2d_widget_update_alignment(emb_2d_widget_class_t *ptClass,
                                           emb_2d_align_t         tAlign,
                                           emb_2d_value_t         iOffsetX,
                                           emb_2d_value_t         iOffsetY);
static bool emb_2d_widget_layout_commit_region(emb_2d_widget_class_t *ptClass,
                                               emb_2d_region_t        tNewRegion);
static bool emb_2d_widget_layout_align_region(emb_2d_widget_class_t *ptClass,
                                              emb_2d_region_t       *ptRegion);
static void emb_2d_widget_layout_realign_descendants(emb_2d_widget_class_t *ptRoot);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  resolve and apply a widget's requested layout
 * @param  ptWidget:  widget being laid out
 * @param  tPosition: requested fixed position
 * @param  tSize:     requested size, with zero selecting automatic size
 * @param  tAlign:    alignment inside the parent
 * @param  iOffsetX:  horizontal alignment offset
 * @param  iOffsetY:  vertical alignment offset
 * @return true when geometry or sizing mode changed
 */
bool emb_2d_widget_layout_apply(emb_2d_widget_t   *ptWidget,
                                emb_2d_location_t  tPosition,
                                emb_2d_size_t      tSize,
                                emb_2d_align_t     tAlign,
                                emb_2d_value_t     iOffsetX,
                                emb_2d_value_t     iOffsetY)
{
    emb_assert(NULL != ptWidget);

    emb_2d_widget_class_t *ptClass  = &ptWidget->tWidgetClass;
    emb_2d_region_t       *ptRegion = &ptClass->tRegion;

    bool bSizingModeChanged = emb_2d_widget_resolve_size(ptWidget, &tSize);

    bool bAlignmentChanged = emb_2d_widget_update_alignment(ptClass, tAlign, iOffsetX, iOffsetY);
    bool bPositionChanged  =    (tPosition.iX != ptRegion->tLocation.iX)
                             || (tPosition.iY != ptRegion->tLocation.iY);
    bool bSizeChanged      =    (tSize.iWidth  != ptRegion->tSize.iWidth)
                             || (tSize.iHeight != ptRegion->tSize.iHeight);

    if(!bAlignmentChanged && !bPositionChanged && !bSizeChanged)
    {
        return bSizingModeChanged;
    }

    emb_2d_region_t tNewRegion = *ptRegion;
    tNewRegion.tSize = tSize;

    /* An alignment edit wins over a position edit. Resizing alone preserves the mode. */
    if(bAlignmentChanged)
    {
        ptClass->bIsAligned = true;
    }
    else if(bPositionChanged || !ptClass->bIsAligned)
    {
        ptClass->bIsAligned = false;
        tNewRegion.tLocation = tPosition;

        if(NULL != ptClass->ptParent)
        {
            emb_2d_region_clamp_position(&tNewRegion, &ptClass->ptParent->tRegion);
        }
    }
    return emb_2d_widget_layout_commit_region(ptClass, tNewRegion) || bSizingModeChanged;
}

/**
 * @brief  set alignment and position the widget using its current size
 * @param  ptWidget: widget to align
 * @param  tAlign:   alignment inside the parent or screen
 * @param  iOffsetX: horizontal alignment offset
 * @param  iOffsetY: vertical alignment offset
 * @return true when the resolved region changed
 * @note   A fixed widget enters aligned mode even if the stored values match.
 */
bool emb_2d_widget_layout_set_alignment(emb_2d_widget_t *ptWidget,
                                        emb_2d_align_t   tAlign,
                                        emb_2d_value_t   iOffsetX,
                                        emb_2d_value_t   iOffsetY)
{
    emb_assert(NULL != ptWidget);
    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    bool bChanged = emb_2d_widget_update_alignment(ptClass, tAlign, iOffsetX, iOffsetY);
    if(!bChanged && ptClass->bIsAligned)
    {
        return false;
    }
    ptClass->bIsAligned = true;
    return emb_2d_widget_layout_realign(ptWidget);
}

/**
 * @brief  reapply stored alignment after the parent or screen changes
 * @param  ptWidget: widget whose current size and alignment are reused
 * @return true when the resolved region changed
 * @note   Fixed widgets and detached roots keep their current position.
 */
bool emb_2d_widget_layout_realign(emb_2d_widget_t *ptWidget)
{
    emb_assert(NULL != ptWidget);
    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    return ptClass->bIsAligned && emb_2d_widget_layout_commit_region(ptClass, ptClass->tRegion);
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/** Compare the stored values independently of fixed or aligned positioning. */
static bool emb_2d_widget_update_alignment(emb_2d_widget_class_t *ptClass,
                                           emb_2d_align_t         tAlign,
                                           emb_2d_value_t         iOffsetX,
                                           emb_2d_value_t         iOffsetY)
{
    if(    ptClass->u4Align  == tAlign
        && ptClass->iOffsetX == iOffsetX
        && ptClass->iOffsetY == iOffsetY)
    {
        return false;
    }

    ptClass->u4Align  = tAlign & 0x0FU;
    ptClass->iOffsetX = iOffsetX;
    ptClass->iOffsetY = iOffsetY;
    return true;
}

/**
 * @brief  resolve and commit a widget's region, then update aligned descendants
 * @param  ptClass:     widget whose region is being updated
 * @param  tNewRegion:  requested region, resolved against widget alignment
 * @return true when the resolved region changed
 */
static bool emb_2d_widget_layout_commit_region(emb_2d_widget_class_t *ptClass,
                                               emb_2d_region_t        tNewRegion)
{
    emb_2d_region_t tOldRegion = ptClass->tRegion;
    emb_2d_widget_layout_align_region(ptClass, &tNewRegion);

    bool bIsChanged =    tOldRegion.tLocation.iX  != tNewRegion.tLocation.iX
                      || tOldRegion.tLocation.iY  != tNewRegion.tLocation.iY
                      || tOldRegion.tSize.iWidth  != tNewRegion.tSize.iWidth
                      || tOldRegion.tSize.iHeight != tNewRegion.tSize.iHeight;

    if(!bIsChanged)
    {
        return false;
    }

    /* Keep the cached paint margins while the layout rectangle changes. */
    ptClass->tDrawBounds.tLocation.iX  += tNewRegion.tLocation.iX  - tOldRegion.tLocation.iX;
    ptClass->tDrawBounds.tLocation.iY  += tNewRegion.tLocation.iY  - tOldRegion.tLocation.iY;
    ptClass->tDrawBounds.tSize.iWidth  += tNewRegion.tSize.iWidth  - tOldRegion.tSize.iWidth;
    ptClass->tDrawBounds.tSize.iHeight += tNewRegion.tSize.iHeight - tOldRegion.tSize.iHeight;
    ptClass->tRegion = tNewRegion;
    emb_2d_widget_layout_realign_descendants(ptClass);
    return true;
}

/**
 * @brief  align a region using its widget's parent or screen as the reference
 * @param  ptClass:  widget whose alignment settings are applied
 * @param  ptRegion: region whose location is updated in place
 * @return true when alignment was applied
 * @note   Detached roots have no reference region and remain unchanged.
 */
static bool emb_2d_widget_layout_align_region(emb_2d_widget_class_t *ptClass,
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
 * @brief  re-align descendants after a widget's region changes
 * @param  ptRoot: widget whose region has already been updated
 * @note   The traversal skips descendants whose parent did not move. Fixed
 *         descendants do not move when an ancestor changes its region.
 */
static void emb_2d_widget_layout_realign_descendants(emb_2d_widget_class_t *ptRoot)
{
    emb_2d_widget_class_t *ptCurrent = emb_2d_widget_tree_next_preorder(ptRoot, ptRoot, true);

    while(NULL != ptCurrent)
    {
        emb_2d_region_t tNewRegion = ptCurrent->tRegion;
        bool bMoved =    emb_2d_widget_layout_align_region(ptCurrent, &tNewRegion)
                      && (    tNewRegion.tLocation.iX != ptCurrent->tRegion.tLocation.iX
                           || tNewRegion.tLocation.iY != ptCurrent->tRegion.tLocation.iY);

        if(bMoved)
        {
            ptCurrent->tDrawBounds.tLocation.iX +=
                tNewRegion.tLocation.iX - ptCurrent->tRegion.tLocation.iX;
            ptCurrent->tDrawBounds.tLocation.iY +=
                tNewRegion.tLocation.iY - ptCurrent->tRegion.tLocation.iY;
            ptCurrent->tRegion.tLocation = tNewRegion.tLocation;
        }

        ptCurrent = emb_2d_widget_tree_next_preorder(ptRoot, ptCurrent, bMoved);
    }
}

/*============================ END ===========================================*/
