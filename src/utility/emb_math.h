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

#ifndef EMB_MATH_H
#define EMB_MATH_H
 
/*============================ INCLUDES ======================================*/
#include <stdint.h>
#include "emb_2d_conf.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
#ifndef MAX
#   define MAX(a,b)	   ((a) > (b) ? (a) : (b))
#endif

#ifndef MIN
#   define MIN(a,b)	   ((a) < (b) ? (a) : (b))
#endif

#ifndef _BV
#   define _BV(__BIT)  ((unsigned)1 << (__BIT))
#endif

#ifndef ABS
#   define ABS(x)      ((x) > 0 ? (x) : -(x))
#endif

/**
 * @brief  round up bit count to bytes
 */
#define EMB_BITS_TO_BYTES_CEIL(bits)    (((bits) + 7U) >> 3)

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  floor(iNumerator / iDenominator) for a positive denominator
 * @param  iNumerator:   the dividend (can be negative)
 * @param  iDenominator: the divisor (must be positive)
 * @return floor of the division
 * @note   C division truncates toward zero, but this gives the floor for
 *         negative numerators: floor(-3/2) = -2, but (-3)/2 = -1 in C.
 */
static inline
int32_t emb_floor_div(int32_t iNumerator, int32_t iDenominator)
{
    int32_t iQuotient = iNumerator / iDenominator;

    return (iNumerator % iDenominator < 0) ? iQuotient - 1 : iQuotient;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  integer square root of a 32-bit unsigned integer
 * @param  wValue: the input value
 * @return the largest integer r such that r*r <= wValue
 */
static inline
uint32_t emb_sqrt(uint32_t wValue)
{
#if defined(__GNUC__) || defined(__clang__)
    uint32_t wLeadingZeros = (uint32_t)__builtin_clz(wValue);
#else
    uint32_t wLeadingZeros = __CLZ(wValue);
#endif
    /* Start at the highest power of four no greater than the input. */
    uint32_t wBit = UINT32_C(1) << ((31U - wLeadingZeros) & ~1U);
    uint32_t wRoot = 0;
    while(wBit != 0)
    {
        if(wValue >= wRoot + wBit)
        {
            wValue -= wRoot + wBit;
            wRoot = (wRoot >> 1) + wBit;
        }
        else
        {
            wRoot >>= 1;
        }
        wBit >>= 2;
    }
    return wRoot;

    // float fValue = (float)wValue;
    // float fHalf = fValue * 0.5f;
    // float fInverseSqrt;
    // uint32_t wBits;
    // memcpy(&wBits, &fValue, sizeof(wBits));
    // wBits = UINT32_C(0x5f3759df) - (wBits >> 1);
    // memcpy(&fInverseSqrt, &wBits, sizeof(fInverseSqrt));
    // fInverseSqrt *= 1.5f - fHalf * fInverseSqrt * fInverseSqrt;
    // fInverseSqrt *= 1.5f - fHalf * fInverseSqrt * fInverseSqrt;

    // uint32_t wRoot = (uint32_t)(fValue * fInverseSqrt);
    // if(wRoot > UINT16_MAX)
    // {
    //     wRoot = UINT16_MAX;
    // }
    // while(wRoot * wRoot > wValue)
    // {
    //     wRoot--;
    // }
    // while(wRoot < UINT16_MAX && (wRoot + 1) * (wRoot + 1) <= wValue)
    // {
    //     wRoot++;
    // }
    // return wRoot;
}

/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* __EMB_MATH_H */
