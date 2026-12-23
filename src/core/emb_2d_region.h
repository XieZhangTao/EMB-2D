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

#ifndef EMB_2D_REGION_H
#define EMB_2D_REGION_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_type.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct{
    emb_2d_value_t iX;                  //!< x in Cartesian coordinate system
    emb_2d_value_t iY;                  //!< y in Cartesian coordinate system
} emb_2d_location_t;

typedef struct{
    emb_2d_value_t iWidth;              //!< width of an rectangular area
    emb_2d_value_t iHeight;             //!< height of an rectangular area
} emb_2d_size_t;

typedef struct{
    emb_2d_location_t tLocation;        //!< the location (top-left corner)
    emb_2d_size_t     tSize;            //!< the size
} emb_2d_region_t;

typedef struct{
    uint16_t hwLeft;              //!< pixels to extend beyond the left edge
    uint16_t hwTop;               //!< pixels to extend beyond the top edge
    uint16_t hwRight;             //!< pixels to extend beyond the right edge
    uint16_t hwBottom;            //!< pixels to extend beyond the bottom edge
} emb_2d_region_margin_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  initialize a 2D region with position and size
 * @param  ptRegion: pointer to the region to initialize
 * @param  iX:       x-coordinate of the top-left corner
 * @param  iY:       y-coordinate of the top-left corner
 * @param  iWidth:   width of the region
 * @param  iHeight:  height of the region
 */
extern
void emb_2d_region_init(emb_2d_region_t *ptRegion,
                        emb_2d_value_t   iX,
                        emb_2d_value_t   iY,
                        emb_2d_value_t   iWidth,
                        emb_2d_value_t   iHeight);

/**
 * @brief  clamp a region's position within a reference region without resizing it
 * @param  ptRegion:    in/out: region whose location is adjusted
 * @param  ptReference: region to fit inside
 * @note   On each axis where ptRegion is too large, its origin is pinned to
 *         the reference origin. An empty reference is ignored.
 */
extern
void emb_2d_region_clamp_position(      emb_2d_region_t *ptRegion,
                                  const emb_2d_region_t *ptReference);

/**
 * @brief  test whether the outer region fully contains the inner region
 * @param  ptOuter: region that defines the enclosing bounds
 * @param  ptInner: region to test against those bounds
 * @return true if ptInner lies entirely within ptOuter, including equal bounds
 */
extern
bool emb_2d_region_contains(const emb_2d_region_t *ptOuter,
                            const emb_2d_region_t *ptInner);

/**
 * @brief  compute the intersection of two regions
 * @param  ptRegionIn0: pointer to the first input region
 * @param  ptRegionIn1: pointer to the second input region
 * @param  ptRegionOut: intersection output, or NULL to test overlap only
 * @return true if the intersection is nonempty, otherwise false
 */
extern
bool emb_2d_region_intersect(const emb_2d_region_t *ptRegionIn0,
                             const emb_2d_region_t *ptRegionIn1,
                                   emb_2d_region_t *ptRegionOut);

/**
 * @brief  compute the minimal enclosing region that contains both input regions
 * @param  ptRegionIn0: pointer to the first input region
 * @param  ptRegionIn1: pointer to the second input region
 * @param  ptRegionOut: pointer to receive the minimal enclosing region
 */
extern
void emb_2d_region_enclose(const emb_2d_region_t *ptRegionIn0,
                           const emb_2d_region_t *ptRegionIn1,
                                 emb_2d_region_t *ptRegionOut);

/**
 * @brief  expand a region outward to the specified grid boundaries
 * @param  ptRegion:          pointer to the region to align
 * @param  chWidthAlignMask:  horizontal alignment mask; zero means one-pixel alignment
 * @param  chHeightAlignMask: vertical alignment mask; zero means one-pixel alignment
 * @note   The caller must provide a non-null, writable region and alignment
 *         masks of the form 2^n - 1, including zero.
 */
extern
void emb_2d_region_align_outward(emb_2d_region_t *ptRegion,
                                 uint8_t chWidthAlignMask,
                                 uint8_t chHeightAlignMask);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  expand a region outward on all four sides
 * @param  tRegion: region to expand
 * @param  tMargin: number of pixels to add to each side
 * @return the expanded region, or the original region if its width or height is non-positive
 */
static inline
emb_2d_region_t emb_2d_region_expand(emb_2d_region_t tRegion, emb_2d_region_margin_t tMargin)
{
    if(tRegion.tSize.iWidth > 0 && tRegion.tSize.iHeight > 0)
    {
        tRegion.tLocation.iX -= tMargin.hwLeft;
        tRegion.tLocation.iY -= tMargin.hwTop;
        tRegion.tSize.iWidth  += tMargin.hwLeft + tMargin.hwRight;
        tRegion.tSize.iHeight += tMargin.hwTop + tMargin.hwBottom;
    }
    return tRegion;
}

/**
 * @brief  test whether a point is inside a region (inclusive left/top, exclusive right/bottom)
 * @param  ptRegion: pointer to the region to test against
 * @param  ptPoint:  pointer to the point location
 * @return true if the point is inside the region, otherwise false
 */
static inline
bool emb_2d_region_point_is_inside(const emb_2d_region_t   *ptRegion,
                                   const emb_2d_location_t *ptPoint)
{
    int32_t iRegionStartX = ptRegion->tLocation.iX;
    int32_t iRegionStartY = ptRegion->tLocation.iY;
    int32_t iRegionEndX   = iRegionStartX + ptRegion->tSize.iWidth;
    int32_t iRegionEndY   = iRegionStartY + ptRegion->tSize.iHeight;

    int32_t iPointX = ptPoint->iX;
    int32_t iPointY = ptPoint->iY;

    return (    (iPointX >= iRegionStartX)
             && (iPointY >= iRegionStartY)
             && (iPointX <  iRegionEndX  )
             && (iPointY <  iRegionEndY  ));
}

/**
 * @brief  test whether a point is inside the largest inscribed circle of a square region
 * @param  ptRegion: pointer to the square region describing the circle bounds
 * @param  ptPoint:  pointer to the point location
 * @return true if the point is inside the circle, otherwise false
 */
static inline
bool emb_2d_region_point_is_inside_circle(const emb_2d_region_t   *ptRegion,
                                          const emb_2d_location_t *ptPoint)
{
    emb_assert(ptRegion != NULL && ptPoint != NULL);
    /* the inscribed circle is only well defined for a square region */
    emb_assert(ptRegion->tSize.iWidth == ptRegion->tSize.iHeight);

    /* The standard equation of a circle: (x - h)^2 + (y - k)^2 = r^2
       h,k is the center coordinates, r is the radius */
    int32_t  iRadius        = ptRegion->tSize.iWidth >> 1;
    int32_t  iCircleCenterX = ptRegion->tLocation.iX + iRadius;
    int32_t  iCircleCenterY = ptRegion->tLocation.iY + iRadius;
    int32_t  iDeltaX        = ptPoint->iX - iCircleCenterX;
    int32_t  iDeltaY        = ptPoint->iY - iCircleCenterY;
    uint32_t uCircleSquare  = (uint32_t)iRadius * iRadius;
    uint32_t uDistance      = (uint32_t)iDeltaX * iDeltaX
                            + (uint32_t)iDeltaY * iDeltaY;

    return (uDistance <= uCircleSquare);
}

/**
 * @brief  test whether a point is inside a region with rounded corners
 * @param  ptRegion: pointer to the region to test against
 * @param  ptPoint:  pointer to the point location
 * @param  iRadius:  corner radius in pixels
 * @return true if the point is inside the rounded region, otherwise false
 */
static inline
bool emb_2d_region_point_is_inside_rounded(const emb_2d_region_t   *ptRegion,
                                           const emb_2d_location_t *ptPoint,
                                           const emb_2d_value_t     iRadius)
{
    emb_assert(ptRegion != NULL && ptPoint != NULL);

    /* 1. Outside the bounding box — early reject */
    if(!emb_2d_region_point_is_inside(ptRegion, ptPoint)) return false;

    int32_t iActualRadius = MIN(ptRegion->tSize.iWidth, ptRegion->tSize.iHeight) >> 1;
    if(iRadius < iActualRadius) iActualRadius = iRadius;
    if(iActualRadius < 0)       iActualRadius = 0;   /* guard against a negative radius */

    int32_t iLeftX   = ptRegion->tLocation.iX + iActualRadius;
    int32_t iRightX  = ptRegion->tLocation.iX + ptRegion->tSize.iWidth - iActualRadius;
    int32_t iTopY    = ptRegion->tLocation.iY + iActualRadius;
    int32_t iBottomY = ptRegion->tLocation.iY + ptRegion->tSize.iHeight - iActualRadius;

    /* 2. Check the cross-shaped center region (covers four side strips).
       If the point is in any strip between two opposite rounded corners,
       it is definitely inside — no circle test needed. */
    if(    (ptPoint->iX >= iLeftX && ptPoint->iX < iRightX )
        || (ptPoint->iY >= iTopY  && ptPoint->iY < iBottomY))
    {
        return true;
    }

    /* 3. Test the four corner arcs:
       each arc center = corner + iActualRadius toward the region center. */
    uint32_t uRadiusSquare = (uint32_t)iActualRadius * (uint32_t)iActualRadius;
    int32_t  iDx, iDy;

    if (ptPoint->iX >= iRightX)
    {
        iDx = ptPoint->iX - iRightX;
        iDy = (ptPoint->iY >= iBottomY)
            ? ptPoint->iY - iBottomY   /* bottom-right corner */
            : ptPoint->iY - iTopY;     /* top-right corner    */
    }
    else
    {
        iDx = ptPoint->iX - iLeftX;
        iDy = (ptPoint->iY >= iBottomY)
            ? ptPoint->iY - iBottomY   /* bottom-left corner */
            : ptPoint->iY - iTopY;     /* top-left corner    */
    }

    /* unsigned squaring, same rationale as emb_2d_region_point_is_inside_circle */
    uint32_t uDistance = (uint32_t)iDx * iDx + (uint32_t)iDy * iDy;

    return (uDistance <= uRadiusSquare);
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif 
#endif /* EMB_2D_REGION_H */
