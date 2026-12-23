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
#include "./mask/emb_2d_mask_arc.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/* Sine of 0..90 degrees in Q15; the other quadrants fold onto this table. The
   peak is 32767 because 32768 would wrap int16_t to negative. */
static const int16_t s_iSinQuarter[] = {
         0,   572,  1144,  1715,  2286,  2856,  3425,  3993,
      4560,  5126,  5690,  6252,  6813,  7371,  7927,  8481,
      9032,  9580, 10126, 10668, 11207, 11743, 12275, 12803,
     13328, 13848, 14365, 14876, 15384, 15886, 16384, 16877,
     17364, 17847, 18324, 18795, 19261, 19720, 20174, 20622,
     21063, 21498, 21926, 22348, 22763, 23170, 23571, 23965,
     24351, 24730, 25102, 25466, 25822, 26170, 26510, 26842,
     27166, 27482, 27789, 28088, 28378, 28660, 28932, 29197,
     29452, 29698, 29935, 30163, 30382, 30592, 30792, 30983,
     31164, 31336, 31499, 31651, 31795, 31928, 32052, 32166,
     32270, 32365, 32449, 32524, 32588, 32643, 32688, 32723,
     32748, 32763, 32767,
};

/*============================ PROTOTYPES ====================================*/
static void emb_2d_mask_arc_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                             emb_2d_value_t             iX,
                                             emb_2d_value_t             iY,
                                             uint16_t                   hwCount,
                                             uint8_t                   *pchCoverage);
static bool emb_2d_mask_arc_get_candidate_span(const emb_2d_mask_shape_t *ptShape,
                                               emb_2d_value_t             iY,
                                               emb_2d_value_t            *piFrom,
                                               emb_2d_value_t            *piTo);
static bool emb_2d_mask_arc_resolve_row_spans(emb_2d_mask_arc_t *ptArc,
                                              emb_2d_value_t     iY,
                                              emb_2d_value_t    *piFrom,
                                              emb_2d_value_t    *piTo,
                                              emb_2d_value_t    *piHoleFrom,
                                              emb_2d_value_t    *piHoleTo);
static void emb_2d_mask_arc_fill_run(emb_2d_mask_arc_t *ptArc,
                                     emb_2d_value_t     iRowX,
                                     int32_t            iYOffset,
                                     emb_2d_value_t     iRunFrom,
                                     emb_2d_value_t     iRunTo,
                                     uint8_t           *pchCoverage);
static int32_t emb_2d_mask_arc_sin_deg_q15(int32_t iAngle);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  bind an annular arc to a generic mask shape
 * @param  ptShape:      non-null shape to initialize
 * @param  ptArc:        non-null arc storage, outliving every use of the shape
 * @param  tCenter:      arc center in global coordinates
 * @param  iRadius:      mid-stroke radius in pixels; values below 1 use 1
 * @param  iStartAngle:  first cut angle in degrees; 0 is +x, angles grow +y
 * @param  iSweep:       swept angle in degrees; 0 after normalization is a full
 *                       ring
 * @param  iWidth:       stroke width in pixels; values below 1 use 1
 * @note   Coverage ramps linearly over one pixel at the radial and angular
 *         edges. Only the row and span callbacks are set.
 */
void emb_2d_mask_arc_init(emb_2d_mask_shape_t *ptShape,
                          emb_2d_mask_arc_t   *ptArc,
                          emb_2d_location_t    tCenter,
                          emb_2d_value_t       iRadius,
                          emb_2d_value_t       iStartAngle,
                          emb_2d_value_t       iSweep,
                          emb_2d_value_t       iWidth)
{
    emb_assert(NULL != ptShape && NULL != ptArc);

    iRadius = MAX(1, iRadius);
    iWidth  = MAX(1, iWidth);
    /* Radius plus half the width must stay within 2048 px: the squared
       distances then fit in int32_t. */
    if(2 * (int32_t)iRadius + iWidth > 2 * 2048)
    {
        *ptShape = (emb_2d_mask_shape_t){0};
        return;
    }

    ptArc->wRadius    = 8 * (int32_t)iRadius;
    ptArc->wHalfWidth = 4 * (int32_t)iWidth;
    ptArc->iCenterX   = 8 * (int32_t)tCenter.iX;
    ptArc->iCenterY   = 8 * (int32_t)tCenter.iY;

    /* Beyond halfWidth + 4 the coverage is zero, so pixels outside this band
       can be skipped without a square root. */
    int32_t iInner = MAX(0, ptArc->wRadius - ptArc->wHalfWidth - 4) / 8;
    int32_t iOuter = (ptArc->wRadius + ptArc->wHalfWidth + 4) / 8 + 1;

    ptArc->iInnerLimit = 64 * iInner * iInner;
    ptArc->iOuterLimit = 64 * iOuter * iOuter;

    int32_t iSweepDegrees = (((int32_t)iSweep % 360) + 360) % 360;
    ptArc->bClosed = (0 == iSweepDegrees);

    /* A sweep wider than a half turn is the complement of the wedge between
       its ends, so measure from the far cut backwards and invert the ramp. */
    int32_t iFrom = iStartAngle;
    int32_t iTo   = iFrom + iSweepDegrees;
    ptArc->iCutSign = (iSweepDegrees <= 180) ? 1 : -1;
    if(ptArc->iCutSign < 0)
    {
        iFrom = iTo;
        iTo   = iStartAngle;
    }

    ptArc->wCutX0 = emb_2d_mask_arc_sin_deg_q15(iFrom + 90) / 2;
    ptArc->wCutY0 = emb_2d_mask_arc_sin_deg_q15(iFrom) / 2;
    ptArc->wCutX1 = emb_2d_mask_arc_sin_deg_q15(iTo + 90) / 2;
    ptArc->wCutY1 = emb_2d_mask_arc_sin_deg_q15(iTo) / 2;

    emb_2d_value_t iExtent = (emb_2d_value_t)(iRadius + iWidth / 2 + 2);
    ptShape->tBounds.tLocation.iX  = (emb_2d_value_t)(tCenter.iX - iExtent);
    ptShape->tBounds.tLocation.iY  = (emb_2d_value_t)(tCenter.iY - iExtent);
    ptShape->tBounds.tSize.iWidth  = (emb_2d_value_t)(2 * iExtent);
    ptShape->tBounds.tSize.iHeight = ptShape->tBounds.tSize.iWidth;
    ptShape->fnGetPixelCoverage    = NULL;
    ptShape->ptContext             = ptArc;
    ptShape->fnGetRowCoverage      = emb_2d_mask_arc_get_row_coverage;
    ptShape->fnGetCandidateSpan    = emb_2d_mask_arc_get_candidate_span;

    /* Prime the row cache with the exclusive bottom edge, which is empty. */
    ptArc->iCachedRow   = (emb_2d_value_t)(tCenter.iY + iExtent);
    ptArc->bCachedEmpty = 1;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  compute the sine of an integer-degree angle in Q15
 * @param  iAngle: angle in degrees; any integer is accepted
 * @return sine scaled by 32768, with the positive peak clamped to 32767
 */
static int32_t emb_2d_mask_arc_sin_deg_q15(int32_t iAngle)
{
    iAngle = ((iAngle % 360) + 360) % 360;

    if(iAngle < 180)
    {
        return (iAngle <= 90) ? s_iSinQuarter[iAngle] : s_iSinQuarter[180 - iAngle];
    }
    return -((iAngle <= 270) ? s_iSinQuarter[iAngle - 180] : s_iSinQuarter[360 - iAngle]);
}

/**
 * @brief  compute A8 coverage for a horizontal run of an arc
 * @param  ptShape:     arc mask shape
 * @param  iX:          first column of the run
 * @param  iY:          row of the run
 * @param  hwCount:     number of pixels in the run
 * @param  pchCoverage: receives one A8 coverage value per pixel
 * @note   The run is cleared first, because the hole between the two runs is
 *         never written.
 */
static void emb_2d_mask_arc_get_row_coverage(const emb_2d_mask_shape_t *ptShape,
                                             emb_2d_value_t             iX,
                                             emb_2d_value_t             iY,
                                             uint16_t                   hwCount,
                                             uint8_t                   *pchCoverage)
{
    emb_2d_mask_arc_t *ptArc = ptShape->ptContext;
    emb_2d_value_t iFrom;
    emb_2d_value_t iTo;
    emb_2d_value_t iHoleFrom;
    emb_2d_value_t iHoleTo;

    memset(pchCoverage, 0, hwCount);
    if(!emb_2d_mask_arc_resolve_row_spans(ptArc, iY, &iFrom, &iTo, &iHoleFrom, &iHoleTo))
    {
        return;
    }

    iFrom = (emb_2d_value_t)MAX((int32_t)iFrom, (int32_t)iX);
    iTo   = (emb_2d_value_t)MIN((int32_t)iTo, (int32_t)iX + hwCount);
    if(iFrom >= iTo)
    {
        return;
    }

    int32_t iYOffset = 8 * (int32_t)iY + 4 - ptArc->iCenterY;

    /* The annulus splits into two runs at the empty hole. */
    emb_2d_value_t iLeftTo = (emb_2d_value_t)MIN((int32_t)iTo, (int32_t)iHoleFrom);
    if(iFrom < iLeftTo)
    {
        emb_2d_mask_arc_fill_run(ptArc, iX, iYOffset, iFrom, iLeftTo, pchCoverage);
    }

    emb_2d_value_t iRightFrom = (emb_2d_value_t)MAX((int32_t)iFrom, (int32_t)iHoleTo);
    if(iRightFrom < iTo)
    {
        emb_2d_mask_arc_fill_run(ptArc, iX, iYOffset, iRightFrom, iTo, pchCoverage);
    }
}

/**
 * @brief  fill one contiguous covered run of an arc row
 * @param  ptArc:       arc state
 * @param  iRowX:       first column of the row buffer
 * @param  iYOffset:    vertical pixel-centre offset from the centre, 1/8 px
 * @param  iRunFrom:    first column of the run
 * @param  iRunTo:      end column of the run, exclusive
 * @param  pchCoverage: row buffer receiving coverage at [x - iRowX]
 * @note   Within a run the squared distance changes by 16 * iXOffset + 64 per
 *         pixel, so the integer square root is carried along; it only moves
 *         per pixel of the ring's thickness, not per pixel of the run.
 */
static void emb_2d_mask_arc_fill_run(emb_2d_mask_arc_t *ptArc,
                                     emb_2d_value_t     iRowX,
                                     int32_t            iYOffset,
                                     emb_2d_value_t     iRunFrom,
                                     emb_2d_value_t     iRunTo,
                                     uint8_t           *pchCoverage)
{
    int32_t iYSquared      = iYOffset * iYOffset;
    int32_t iXOffset       = 8 * (int32_t)iRunFrom + 4 - ptArc->iCenterX;
    int32_t iSquared       = iXOffset * iXOffset + iYSquared;
    int32_t iRadius        = (int32_t)emb_sqrt((uint32_t)iSquared);
    int32_t iRadiusSquared = iRadius * iRadius;

    for(emb_2d_value_t iPixel = iRunFrom; iPixel < iRunTo; iPixel++)
    {
        if(iPixel != iRunFrom)
        {
            /* Step to the next column. iSquared is exactly the value
               emb_sqrt() would be given for it. */
            iSquared += 16 * iXOffset + 64;
            iXOffset += 8;

            /* Keep iRadiusSquared <= iSquared < (iRadius + 1)^2, which is
               the invariant returned by emb_sqrt(). Within a run the
               squared distance can fall as well as rise because a row with
               no hole crosses the centre column. */
            while(iRadiusSquared > iSquared)
            {
                iRadiusSquared -= 2 * iRadius - 1;
                iRadius--;
            }
            while(iRadiusSquared + 2 * iRadius + 1 <= iSquared)
            {
                iRadiusSquared += 2 * iRadius + 1;
                iRadius++;
            }
        }

        /* Radial ramp: distance to the nearest edge of the stroke. */
        int32_t iRamp = ptArc->wHalfWidth + 4 - ABS(iRadius - ptArc->wRadius);

        if(!ptArc->bClosed)
        {
            /* Angular ramp: signed distance to the nearer cut line. The cuts
               run through the centre, so their Q14 unit vectors need no
               division. */
            int32_t iCut0 = (ptArc->wCutX0 * iYOffset - ptArc->wCutY0 * iXOffset) >> 14;
            int32_t iCut1 = (iXOffset * ptArc->wCutY1 - iYOffset * ptArc->wCutX1) >> 14;
            int32_t iCut  = MIN(iCut0, iCut1) * ptArc->iCutSign + 4;

            iRamp = MIN(iRamp, iCut);
        }

        pchCoverage[iPixel - iRowX] = emb_2d_mask_ramp_to_coverage(iRamp);
    }
}

/**
 * @brief  find the candidate columns and annular hole of one row
 * @param  ptArc:       arc state, including the row cache
 * @param  iY:          row in global coordinates
 * @param  piFrom:      receives the first candidate column
 * @param  piTo:        receives the candidate end column, exclusive
 * @param  piHoleFrom:  receives the first column of the hole
 * @param  piHoleTo:    receives the hole end column, exclusive
 * @return false when the row has no candidate columns
 * @note   On success, [*piFrom, *piTo) is the outer annulus range. Pixels in
 *         [*piHoleFrom, *piHoleTo) are empty and may be skipped by callers.
 */
static bool emb_2d_mask_arc_resolve_row_spans(emb_2d_mask_arc_t *ptArc,
                                              emb_2d_value_t     iY,
                                              emb_2d_value_t    *piFrom,
                                              emb_2d_value_t    *piTo,
                                              emb_2d_value_t    *piHoleFrom,
                                              emb_2d_value_t    *piHoleTo)
{
    /* Rows are fetched in chunks, so reuse the ranges of the row just worked
       out. */
    if(iY == ptArc->iCachedRow)
    {
        if(ptArc->bCachedEmpty)
        {
            return false;
        }
        *piFrom     = ptArc->iCachedFrom;
        *piTo       = ptArc->iCachedTo;
        *piHoleFrom = ptArc->iCachedHoleFrom;
        *piHoleTo   = ptArc->iCachedHoleTo;
        return true;
    }
    ptArc->iCachedRow = iY;

    emb_2d_value_t iFrom;
    emb_2d_value_t iTo;
    emb_2d_value_t iHoleFrom;
    emb_2d_value_t iHoleTo;

    int32_t iYOffset = 8 * (int32_t)iY + 4 - ptArc->iCenterY;
    int32_t iOutside = ptArc->iOuterLimit - iYOffset * iYOffset;

    if(iOutside < 0)
    {
        ptArc->bCachedEmpty = 1;
        return false;
    }

    /* A column can be non-zero only when |iXOffset| <= iReach. For a column
       offset u from the center, iXOffset is 8u + 4. */
    int32_t iReach = (0 == iOutside) ? 0 : (int32_t)emb_sqrt((uint32_t)iOutside);
    int32_t iFromOffset;
    int32_t iToOffset;
    emb_2d_mask_columns_within_reach(iReach, 4, &iFromOffset, &iToOffset);

    int32_t iCenterColumn = ptArc->iCenterX / 8;    /* exact: 8 * a column */
    iFrom = (emb_2d_value_t)(iCenterColumn + iFromOffset);
    iTo   = (emb_2d_value_t)(iCenterColumn + iToOffset);

    /* The hole satisfies iXOffset^2 < iInside. */
    int32_t iInside = ptArc->iInnerLimit - iYOffset * iYOffset;
    if(iInside <= 0)
    {
        iHoleFrom = iFrom;
        iHoleTo   = iFrom;
    }
    else
    {
        int32_t iHoleReach = (1 == iInside) ? 0 : (int32_t)emb_sqrt((uint32_t)(iInside - 1));
        int32_t iHoleFromOffset;
        int32_t iHoleToOffset;
        emb_2d_mask_columns_within_reach(iHoleReach, 4, &iHoleFromOffset, &iHoleToOffset);
        iHoleFrom = (emb_2d_value_t)(iCenterColumn + iHoleFromOffset);
        iHoleTo   = (emb_2d_value_t)(iCenterColumn + iHoleToOffset);
    }

    ptArc->bCachedEmpty    = (iFrom >= iTo);
    ptArc->iCachedFrom     = iFrom;
    ptArc->iCachedTo       = iTo;
    ptArc->iCachedHoleFrom = iHoleFrom;
    ptArc->iCachedHoleTo   = iHoleTo;

    if(ptArc->bCachedEmpty)
    {
        return false;
    }
    *piFrom     = iFrom;
    *piTo       = iTo;
    *piHoleFrom = iHoleFrom;
    *piHoleTo   = iHoleTo;
    return true;
}

/**
 * @brief  find the candidate columns of one arc row
 * @param  ptShape: arc mask shape
 * @param  iY:      row in global coordinates
 * @param  piFrom:  receives the first candidate column
 * @param  piTo:    receives the candidate end column, exclusive
 * @return false when the row has no candidate columns
 */
static bool emb_2d_mask_arc_get_candidate_span(const emb_2d_mask_shape_t *ptShape,
                                               emb_2d_value_t             iY,
                                               emb_2d_value_t            *piFrom,
                                               emb_2d_value_t            *piTo)
{
    emb_2d_value_t iHoleFrom;
    emb_2d_value_t iHoleTo;

    return emb_2d_mask_arc_resolve_row_spans(ptShape->ptContext, iY,
                                             piFrom, piTo, &iHoleFrom, &iHoleTo);
}

/*============================ END ===========================================*/
