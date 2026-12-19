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

#ifndef EMB_2D_POSITION_H
#define EMB_2D_POSITION_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_region.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/* An alignment is (horizontal | vertical); 
   the two components use separate bits. */
#define EMB_2D_ALIGN_H_LEFT         0x00u
#define EMB_2D_ALIGN_H_CENTER       0x01u
#define EMB_2D_ALIGN_H_RIGHT        0x02u
#define EMB_2D_ALIGN_H_MASK         0x03u

#define EMB_2D_ALIGN_V_TOP          0x00u
#define EMB_2D_ALIGN_V_MIDDLE       0x04u
#define EMB_2D_ALIGN_V_BOTTOM       0x08u
#define EMB_2D_ALIGN_V_MASK         0x0Cu

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
enum{
    EMB_2D_ALIGN_TOP_LEFT       = EMB_2D_ALIGN_V_TOP    | EMB_2D_ALIGN_H_LEFT,
    EMB_2D_ALIGN_TOP_CENTER     = EMB_2D_ALIGN_V_TOP    | EMB_2D_ALIGN_H_CENTER,
    EMB_2D_ALIGN_TOP_RIGHT      = EMB_2D_ALIGN_V_TOP    | EMB_2D_ALIGN_H_RIGHT,
    EMB_2D_ALIGN_MIDDLE_LEFT    = EMB_2D_ALIGN_V_MIDDLE | EMB_2D_ALIGN_H_LEFT,
    EMB_2D_ALIGN_CENTER         = EMB_2D_ALIGN_V_MIDDLE | EMB_2D_ALIGN_H_CENTER,
    EMB_2D_ALIGN_MIDDLE_RIGHT   = EMB_2D_ALIGN_V_MIDDLE | EMB_2D_ALIGN_H_RIGHT,
    EMB_2D_ALIGN_BOTTOM_LEFT    = EMB_2D_ALIGN_V_BOTTOM | EMB_2D_ALIGN_H_LEFT,
    EMB_2D_ALIGN_BOTTOM_CENTER  = EMB_2D_ALIGN_V_BOTTOM | EMB_2D_ALIGN_H_CENTER,
    EMB_2D_ALIGN_BOTTOM_RIGHT   = EMB_2D_ALIGN_V_BOTTOM | EMB_2D_ALIGN_H_RIGHT,
};
typedef uint8_t emb_2d_align_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  align a region's anchor with the corresponding anchor of a reference region
 * @param  ptRegion:    writable region; its size is read and its location
 *                      is overwritten
 * @param  ptReference: reference region in global coordinates
 * @param  tAlign:      alignment modes
 * @param  iOffsetX:    signed x offset applied after alignment; positive is right
 * @param  iOffsetY:    signed y offset applied after alignment; positive is down
 */
extern
void emb_2d_position_align_region(      emb_2d_region_t *ptRegion,
                                  const emb_2d_region_t *ptReference,
                                        emb_2d_align_t   tAlign,
                                        emb_2d_value_t   iOffsetX,
                                        emb_2d_value_t   iOffsetY);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_POSITION_H */
