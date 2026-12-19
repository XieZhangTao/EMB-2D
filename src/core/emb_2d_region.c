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
#include "./core/emb_2d_region.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  initialize a 2D region with position and size
 * @param  ptRegion: pointer to the region to initialize
 * @param  iX:       x-coordinate of the top-left corner
 * @param  iY:       y-coordinate of the top-left corner
 * @param  iWidth:   width of the region
 * @param  iHeight:  height of the region
 */
void emb_2d_region_init(emb_2d_region_t *ptRegion,
                        emb_2d_value_t   iX,
                        emb_2d_value_t   iY,
                        emb_2d_value_t   iWidth,
                        emb_2d_value_t   iHeight)
{
    emb_assert(ptRegion != NULL);

    ptRegion->tLocation.iX  = iX;
    ptRegion->tLocation.iY  = iY;
    ptRegion->tSize.iWidth  = iWidth;
    ptRegion->tSize.iHeight = iHeight;
}

/**
 * @brief  clamp a region's location so it fits inside a reference region
 * @param  ptRegion:    in/out: region whose location is adjusted
 * @param  ptReference: region to fit inside
 */
void emb_2d_region_clamp(      emb_2d_region_t *ptRegion,
                         const emb_2d_region_t *ptReference)
{
    emb_assert(NULL != ptRegion && NULL != ptReference);

    if (    ptReference->tSize.iWidth  <= 0
         || ptReference->tSize.iHeight <= 0)
    {
        return;
    }

    int32_t iMinX = ptReference->tLocation.iX;
    int32_t iMinY = ptReference->tLocation.iY;
    int32_t iMaxX = iMinX + ptReference->tSize.iWidth  - ptRegion->tSize.iWidth;
    int32_t iMaxY = iMinY + ptReference->tSize.iHeight - ptRegion->tSize.iHeight;
    int32_t iX    = ptRegion->tLocation.iX;
    int32_t iY    = ptRegion->tLocation.iY;

    if (iX > iMaxX) iX = iMaxX;
    if (iY > iMaxY) iY = iMaxY;
    if (iX < iMinX) iX = iMinX;
    if (iY < iMinY) iY = iMinY;

    ptRegion->tLocation.iX = (emb_2d_value_t)iX;
    ptRegion->tLocation.iY = (emb_2d_value_t)iY;
}

/**
 * @brief  test whether the outer region fully contains the inner region
 * @param  ptOuter: region that defines the enclosing bounds
 * @param  ptInner: region to test against those bounds
 * @return true if ptInner lies entirely within ptOuter, including equal bounds
 */
bool emb_2d_region_is_containing(const emb_2d_region_t *ptOuter,
                                 const emb_2d_region_t *ptInner)
{
    emb_assert(ptOuter != NULL && ptInner != NULL);

    int32_t iOuterLeft   = ptOuter->tLocation.iX;
    int32_t iOuterTop    = ptOuter->tLocation.iY;
    int32_t iOuterRight  = iOuterLeft + ptOuter->tSize.iWidth;
    int32_t iOuterBottom = iOuterTop  + ptOuter->tSize.iHeight;

    int32_t iInnerLeft   = ptInner->tLocation.iX;
    int32_t iInnerTop    = ptInner->tLocation.iY;
    int32_t iInnerRight  = iInnerLeft + ptInner->tSize.iWidth;
    int32_t iInnerBottom = iInnerTop  + ptInner->tSize.iHeight;

    return (    (iInnerLeft   >= iOuterLeft)
             && (iInnerTop    >= iOuterTop)
             && (iInnerRight  <= iOuterRight)
             && (iInnerBottom <= iOuterBottom));
}

/**
 * @brief  compute the intersection of two regions
 * @param  ptRegionIn0: pointer to the first input region
 * @param  ptRegionIn1: pointer to the second input region
 * @param  ptRegionOut: optional pointer to receive the intersection region
 * @return true if the intersection is nonempty, otherwise false
 */
bool emb_2d_region_intersect_get(const emb_2d_region_t *ptRegionIn0,
                                 const emb_2d_region_t *ptRegionIn1,
                                       emb_2d_region_t *ptRegionOut)
{
    emb_assert(NULL != ptRegionIn0 && NULL != ptRegionIn1);

    int32_t iRegionStartX0 = ptRegionIn0->tLocation.iX;
    int32_t iRegionStartY0 = ptRegionIn0->tLocation.iY;
    int32_t iRegionEndX0   = iRegionStartX0 + ptRegionIn0->tSize.iWidth;
    int32_t iRegionEndY0   = iRegionStartY0 + ptRegionIn0->tSize.iHeight;

    int32_t iRegionStartX1 = ptRegionIn1->tLocation.iX;
    int32_t iRegionStartY1 = ptRegionIn1->tLocation.iY;
    int32_t iRegionEndX1   = iRegionStartX1 + ptRegionIn1->tSize.iWidth;
    int32_t iRegionEndY1   = iRegionStartY1 + ptRegionIn1->tSize.iHeight;

    int32_t iLeft   = MAX(iRegionStartX0, iRegionStartX1);
    int32_t iTop    = MAX(iRegionStartY0, iRegionStartY1);
    int32_t iRight  = MIN(iRegionEndX0, iRegionEndX1);
    int32_t iBottom = MIN(iRegionEndY0, iRegionEndY1);

    if (iLeft >= iRight || iTop >= iBottom)
    {
        return false;
    }

    if (NULL != ptRegionOut)
    {
        ptRegionOut->tLocation.iX  = iLeft;
        ptRegionOut->tLocation.iY  = iTop;
        ptRegionOut->tSize.iWidth  = iRight - iLeft;
        ptRegionOut->tSize.iHeight = iBottom - iTop;
    }

    return true;
}

/**
 * @brief  compute the minimal enclosing region that contains both input regions
 * @param  ptRegionIn0: pointer to the first input region
 * @param  ptRegionIn1: pointer to the second input region
 * @param  ptRegionOut: pointer to receive the minimal enclosing region
 * @return true on success (always true except when pointers are invalid)
 */
bool emb_2d_region_minimal_enclosure_get(const emb_2d_region_t *ptRegionIn0,
                                         const emb_2d_region_t *ptRegionIn1,
                                               emb_2d_region_t *ptRegionOut)
{
    emb_assert(    NULL != ptRegionIn0
                && NULL != ptRegionIn1
                && NULL != ptRegionOut);

    if ((ptRegionIn0->tSize.iWidth <= 0) || (ptRegionIn0->tSize.iHeight <= 0))
    {
        *ptRegionOut = *ptRegionIn1;
        return true;
    }
    if ((ptRegionIn1->tSize.iWidth <= 0) || (ptRegionIn1->tSize.iHeight <= 0))
    {
        *ptRegionOut = *ptRegionIn0;
        return true;
    }

    int32_t iRegionStartX0 = ptRegionIn0->tLocation.iX;
    int32_t iRegionStartY0 = ptRegionIn0->tLocation.iY;
    int32_t iRegionEndX0   = iRegionStartX0 + ptRegionIn0->tSize.iWidth;
    int32_t iRegionEndY0   = iRegionStartY0 + ptRegionIn0->tSize.iHeight;

    int32_t iRegionStartX1 = ptRegionIn1->tLocation.iX;
    int32_t iRegionStartY1 = ptRegionIn1->tLocation.iY;
    int32_t iRegionEndX1   = iRegionStartX1 + ptRegionIn1->tSize.iWidth;
    int32_t iRegionEndY1   = iRegionStartY1 + ptRegionIn1->tSize.iHeight;


    emb_2d_location_t tTopLeft;
    tTopLeft.iX = MIN(iRegionStartX0, iRegionStartX1);
    tTopLeft.iY = MIN(iRegionStartY0, iRegionStartY1);

    emb_2d_location_t tBottomRight;
    tBottomRight.iX = MAX(iRegionEndX0, iRegionEndX1);
    tBottomRight.iY = MAX(iRegionEndY0, iRegionEndY1);

    ptRegionOut->tLocation     = tTopLeft;
    ptRegionOut->tSize.iWidth  = tBottomRight.iX - tTopLeft.iX;
    ptRegionOut->tSize.iHeight = tBottomRight.iY - tTopLeft.iY;

    return true;
}

/**
 * @brief  align a region to the specified grid
 * @param  ptRegion:          pointer to the region to align
 * @param  chWidthAlignMask:  horizontal alignment mask; zero means one-pixel alignment
 * @param  chHeightAlignMask: vertical alignment mask; zero means one-pixel alignment
 */
void emb_2d_region_align(emb_2d_region_t *ptRegion,
                         uint8_t chWidthAlignMask,
                         uint8_t chHeightAlignMask)
{
    emb_assert(NULL != ptRegion);

    if(chWidthAlignMask)
    {
        int32_t iRegionRight  = (int32_t)ptRegion->tLocation.iX + ptRegion->tSize.iWidth;
        int32_t iAlignedLeft  = (int32_t)ptRegion->tLocation.iX & ~chWidthAlignMask;
        int32_t iAlignedRight = (iRegionRight + chWidthAlignMask) & ~chWidthAlignMask;

        ptRegion->tLocation.iX = iAlignedLeft;
        ptRegion->tSize.iWidth = iAlignedRight - iAlignedLeft;
    }

    if(chHeightAlignMask)
    {
        int32_t iRegionBottom  = (int32_t)ptRegion->tLocation.iY + ptRegion->tSize.iHeight;
        int32_t iAlignedTop    = (int32_t)ptRegion->tLocation.iY & ~chHeightAlignMask;
        int32_t iAlignedBottom = (iRegionBottom + chHeightAlignMask) & ~chHeightAlignMask;

        ptRegion->tLocation.iY  = iAlignedTop;
        ptRegion->tSize.iHeight = iAlignedBottom - iAlignedTop;
    }
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
