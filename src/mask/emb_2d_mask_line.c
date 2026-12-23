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
#include "./mask/emb_2d_mask_line.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
static void emb_2d_mask_line_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                              emb_2d_value_t             iX,
                                              emb_2d_value_t             iY,
                                              uint16_t                   hwCount,
                                              uint8_t                   *pchCoverage);
static bool emb_2d_mask_line_get_candidate_span(const emb_2d_mask_shape_t *ptShape,
                                                emb_2d_value_t             iY,
                                                emb_2d_value_t            *piFrom,
                                                emb_2d_value_t            *piTo);
static bool emb_2d_mask_line_clip_span(int32_t  iSlope,
                                       int32_t  iOffset,
                                       int32_t  iLow,
                                       int32_t  iHigh,
                                       int32_t *piFrom,
                                       int32_t *piTo);
static bool emb_2d_mask_line_get_cap_span(int32_t  iBias,
                                          int32_t  iDY,
                                          int32_t  iReach,
                                          int32_t *piFrom,
                                          int32_t *piTo);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  bind a line segment to a generic mask shape
 * @param  ptShape: non-null shape to initialize
 * @param  ptLine:  non-null line storage, outliving every use of the shape
 * @param  tStart:  first endpoint in global coordinates
 * @param  tEnd:    second endpoint in global coordinates
 * @param  iWidth:  stroke width in pixels; values below 1 use 1
 * @note   Each endpoint delta must fit within 2048 pixels on both axes.
 *         Coverage ramps linearly over one pixel at the stroke edge and across
 *         the round caps. Only the row callback is always set; the span
 *         callback is enabled when it can skip enough of a row safely.
 */
void emb_2d_mask_line_init(emb_2d_mask_shape_t *ptShape,
                           emb_2d_mask_line_t  *ptLine,
                           emb_2d_location_t    tStart,
                           emb_2d_location_t    tEnd,
                           emb_2d_value_t       iWidth)
{
    emb_assert(NULL != ptShape && NULL != ptLine);

    iWidth = MAX(1, iWidth);
    ptLine->wHalfWidth = 4 * (int32_t)iWidth;

    /* Pixel centers in 1/8 pixels; the endpoint sits on the corner between
       pixels, as a region's location does. */
    ptLine->iX0   = 8 * (int32_t)tStart.iX;
    ptLine->iY0   = 8 * (int32_t)tStart.iY;
    ptLine->iEndX = 8 * ((int32_t)tEnd.iX - tStart.iX);
    ptLine->iEndY = 8 * ((int32_t)tEnd.iY - tStart.iY);

    emb_assert(ABS(ptLine->iEndX) <= 8 * 2048 && ABS(ptLine->iEndY) <= 8 * 2048);

    uint32_t wLengthSquared = (uint32_t)(ptLine->iEndX * ptLine->iEndX
                                       + ptLine->iEndY * ptLine->iEndY);

    if(0 == wLengthSquared)
    {
        ptLine->wLength = 0;
        ptLine->wUnitX  = 0;
        ptLine->wUnitY  = 0;
    }
    else
    {
        ptLine->wLength = (int32_t)emb_sqrt(wLengthSquared);
        ptLine->wUnitX  = ptLine->iEndX * 16384 / ptLine->wLength;
        ptLine->wUnitY  = ptLine->iEndY * 16384 / ptLine->wLength;
    }

    /* The round caps extend beyond each endpoint by half the stroke width,
       plus one pixel of anti-aliasing slack. */
    emb_2d_value_t iExtent         = (emb_2d_value_t)(iWidth / 2 + 1);
    ptShape->tBounds.tLocation.iX  = (emb_2d_value_t)(MIN(tStart.iX, tEnd.iX) - iExtent);
    ptShape->tBounds.tLocation.iY  = (emb_2d_value_t)(MIN(tStart.iY, tEnd.iY) - iExtent);
    ptShape->tBounds.tSize.iWidth  = (emb_2d_value_t)(ABS(tEnd.iX - tStart.iX) + 2 * iExtent);
    ptShape->tBounds.tSize.iHeight = (emb_2d_value_t)(ABS(tEnd.iY - tStart.iY) + 2 * iExtent);
    ptShape->fnGetPixelCoverage    = NULL;
    ptShape->ptContext             = ptLine;
    ptShape->fnGetRowCoverage      = emb_2d_mask_line_get_row_coverage;

    /* Working out the span of a row costs a few divisions. It only pays when
       the bounding box is much wider than the stroke, as for a diagonal line;
       a vertical line has nothing to skip. */
    ptShape->fnGetCandidateSpan    = (ptShape->tBounds.tSize.iWidth
                                      >= 4 * (int32_t)iWidth + EMB_2D_MASK_LINE_SPAN_MIN_EXTRA)
                                   ? emb_2d_mask_line_get_candidate_span
                                   : NULL;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  narrow a column interval to a linear inequality
 * @param  iSlope:  slope of the linear expression
 * @param  iOffset: constant term of the linear expression
 * @param  iLow:    inclusive lower bound of the expression
 * @param  iHigh:   exclusive upper bound of the expression
 * @param  piFrom:  in/out interval start; narrowed in place
 * @param  piTo:    in/out interval end, exclusive; narrowed in place
 * @return false when the narrowed interval is empty
 */
static bool emb_2d_mask_line_clip_span(int32_t  iSlope,
                                       int32_t  iOffset,
                                       int32_t  iLow,
                                       int32_t  iHigh,
                                       int32_t *piFrom,
                                       int32_t *piTo)
{
    int32_t iFrom;
    int32_t iTo;

    if(0 == iSlope)
    {
        return iLow <= iOffset && iOffset < iHigh;
    }
    if(iSlope > 0)
    {
        /* Solve iLow <= iSlope * u + iOffset < iHigh for u. Negating the floor
           division turns it into a ceiling. */
        iFrom = -emb_floor_div(iOffset - iLow, iSlope);
        iTo   = -emb_floor_div(iOffset - iHigh, iSlope);
    }
    else
    {
        iFrom = emb_floor_div(iOffset - iHigh, -iSlope) + 1;
        iTo   = emb_floor_div(iOffset - iLow, -iSlope) + 1;
    }
    *piFrom = MAX(*piFrom, iFrom);
    *piTo   = MIN(*piTo, iTo);
    return *piFrom < *piTo;
}

/**
 * @brief  find the columns touched by a round cap on one row
 * @param  iBias:  point offset from the center of pixel column 0, so column u
 *                 is at 8u + iBias
 * @param  iDY:    vertical offset of the row from the point
 * @param  iReach: cap radius in 1/8-pixel units
 * @param  piFrom: receives the first touched column
 * @param  piTo:   receives the touched end column, exclusive
 * @return false when the row does not reach the cap
 */
static bool emb_2d_mask_line_get_cap_span(int32_t  iBias,
                                          int32_t  iDY,
                                          int32_t  iReach,
                                          int32_t *piFrom,
                                          int32_t *piTo)
{
    /* A pixel center is covered only if DX^2 + DY^2 < iReach^2. */
    int32_t iRemain = iReach * iReach - iDY * iDY;
    int32_t iSpan;

    if(iRemain <= 0)
    {
        return false;
    }
    /* DX^2 <= iRemain - 1, and emb_sqrt() does not take 0 */
    iSpan = (1 == iRemain) ? 0 : (int32_t)emb_sqrt((uint32_t)(iRemain - 1));

    emb_2d_mask_columns_within_reach(iSpan, iBias, piFrom, piTo);
    return *piFrom < *piTo;
}

/**
 * @brief  find the columns of a row that can have non-zero coverage
 * @param  ptShape: line mask shape
 * @param  iY:      row in global coordinates
 * @param  piFrom:  receives the first candidate column
 * @param  piTo:    receives the candidate end column, exclusive
 * @return false when the row has no candidate columns
 * @note   The returned range is a superset of the pixels that get_row_coverage can
 *         cover, so callers may skip pixels outside it safely.
 */
static bool emb_2d_mask_line_get_candidate_span(const emb_2d_mask_shape_t *ptShape,
                                                emb_2d_value_t             iY,
                                                emb_2d_value_t            *piFrom,
                                                emb_2d_value_t            *piTo)
{
    const emb_2d_mask_line_t *ptLine = ptShape->ptContext;
    int32_t iReach = ptLine->wHalfWidth + 4;

    if(iReach > EMB_2D_MASK_LINE_SPAN_MAX_REACH)
    {
        /* The products below could overflow, so do not restrict the row. */
        *piFrom = ptShape->tBounds.tLocation.iX;
        *piTo   = (emb_2d_value_t)(*piFrom + ptShape->tBounds.tSize.iWidth);
        return true;
    }

    int32_t iColumn0 = ptLine->iX0 / 8;         /* exact: iX0 is 8 * a column */
    int32_t iDY      = 8 * (int32_t)iY + 4 - ptLine->iY0;
    int32_t iFrom    = INT32_MAX;
    int32_t iTo      = INT32_MIN;

    /* Along the segment: 0 <= dot < length and |cross| < R. For column
       iColumn0 + u, the offset from the first endpoint is (8u + 4, iDY). */
    int32_t iSegFrom = INT32_MIN;
    int32_t iSegTo   = INT32_MAX;
    if(    emb_2d_mask_line_clip_span(8 * ptLine->wUnitX,
                                      4 * ptLine->wUnitX + iDY * ptLine->wUnitY,
                                      0,
                                      ptLine->wLength * 16384,
                                      &iSegFrom,
                                      &iSegTo)
        && emb_2d_mask_line_clip_span(8 * ptLine->wUnitY,
                                      4 * ptLine->wUnitY - iDY * ptLine->wUnitX,
                                      (1 - iReach) * 16384,
                                      iReach * 16384,
                                      &iSegFrom,
                                      &iSegTo))
    {
        iFrom = iSegFrom;
        iTo   = iSegTo;
    }

    /* Unite with the round cap at each endpoint. */
    int32_t iCapFrom;
    int32_t iCapTo;
    if(emb_2d_mask_line_get_cap_span(4, iDY, iReach, &iCapFrom, &iCapTo))
    {
        iFrom = MIN(iFrom, iCapFrom);
        iTo   = MAX(iTo, iCapTo);
    }
    if(emb_2d_mask_line_get_cap_span(4 - ptLine->iEndX,
                                     iDY - ptLine->iEndY,
                                     iReach,
                                     &iCapFrom,
                                     &iCapTo))
    {
        iFrom = MIN(iFrom, iCapFrom);
        iTo   = MAX(iTo, iCapTo);
    }
    if(iFrom >= iTo)
    {
        return false;
    }
    *piFrom = (emb_2d_value_t)(iColumn0 + iFrom);
    *piTo   = (emb_2d_value_t)(iColumn0 + iTo);
    return true;
}

/**
 * @brief  compute A8 coverage for a horizontal run of a line
 * @param  ptShape:     line mask shape
 * @param  iX:          first column of the run
 * @param  iY:          row of the run
 * @param  hwCount:     number of pixels in the run
 * @param  pchCoverage: receives one A8 coverage value per pixel
 * @note   Coverage is derived from the distance to the segment and its round
 *         caps, with a one-pixel anti-aliasing ramp at the stroke edge.
 */
static void emb_2d_mask_line_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                              emb_2d_value_t             iX,
                                              emb_2d_value_t             iY,
                                              uint16_t                   hwCount,
                                              uint8_t                   *pchCoverage)
{
    const emb_2d_mask_line_t *ptLine = ptShape->ptContext;
    int32_t iX8 = 8 * (int32_t)iX + 4;
    int32_t iY8 = 8 * (int32_t)iY + 4;

    for(uint16_t hwIndex = 0; hwIndex < hwCount; hwIndex++, iX8 += 8)
    {
        int32_t iDX   = iX8 - ptLine->iX0;
        int32_t iDY   = iY8 - ptLine->iY0;
        int32_t iDot  = (iDX * ptLine->wUnitX + iDY * ptLine->wUnitY) >> 14;
        int32_t iDistance;

        if(0 <= iDot && iDot < ptLine->wLength)
        {
            iDistance = ABS((iDX * ptLine->wUnitY - iDY * ptLine->wUnitX) >> 14);
        }
        else
        {
            if(iDot >= ptLine->wLength)
            {
                /* Beyond the far end, so measure from that end. */
                iDX -= ptLine->iEndX;
                iDY -= ptLine->iEndY;
            }
            iDistance = (int32_t)emb_sqrt((uint32_t)(iDX * iDX + iDY * iDY));
        }

        int32_t iRamp = ptLine->wHalfWidth + 4 - iDistance;
        pchCoverage[hwIndex] = emb_2d_mask_ramp_to_coverage(iRamp);
    }
}

/*============================ END ===========================================*/
