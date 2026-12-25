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

#ifndef EMB_2D_COLOR_H
#define EMB_2D_COLOR_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_type.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/* Pack native RGB565 channels: R and B in 0..31, G in 0..63. */
#define EMB_2D_RGB565_PACK(R, G, B)                       \
    ((emb_2d_color_t)(((uint32_t)(R) << 11) |             \
                      ((uint32_t)(G) << 5)  |             \
                       (uint32_t)(B)))

/* macros for creating color instances */
#define EMB_2D_RGB565_MAKE(R, G, B)                       \
    ((emb_2d_color_t)(                                    \
        (((uint16_t)(R) & 0xF8U) << 8) |                  \
        (((uint16_t)(G) & 0xFCU) << 3) |                  \
        (((uint16_t)(B) & 0xF8U) >> 3)))
#define EMB_2D_RGB565_MAKE_SWAP(R, G, B)                  \
    ((emb_2d_color_t)(                                    \
        (((uint16_t)(G) & 0xE0U) >> 5) |                  \
        (((uint16_t)(R) & 0xF8U))      |                  \
        (((uint16_t)(B) & 0xF8U) << 5) |                  \
        (((uint16_t)(G) & 0x1CU) << 11)))

#define rgb(R, G, B) EMB_2D_RGB565_MAKE(R, G, B)

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef uint16_t emb_2d_color_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_COLOR_H */
