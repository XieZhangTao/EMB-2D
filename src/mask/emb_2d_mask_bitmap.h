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

#ifndef EMB_2D_MASK_BITMAP_H
#define EMB_2D_MASK_BITMAP_H

/*============================ INCLUDES ======================================*/
#include "./mask/emb_2d_mask.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    const uint8_t *pchData;  /*!< packed row-major pixel data       */
    emb_2d_size_t  tSize;    /*!< bitmap width and height in pixels */
    uint8_t        chBpp;    /*!< bits per pixel: 1, 2, 4 or 8      */
} emb_2d_mask_bitmap_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  bind a packed bitmap to a generic mask shape
 * @param  ptShape:   non-null shape to initialize
 * @param  ptBitmap:  non-null bitmap that must outlive every use of the shape
 * @param  tLocation: global location of the bitmap's top-left pixel
 * @note   The bitmap data stays read-only: the shape exposes only the row
 *         callback, the per-pixel and span callbacks are left unset.
 */
extern
void emb_2d_mask_bitmap_init(      emb_2d_mask_shape_t  *ptShape,
                             const emb_2d_mask_bitmap_t *ptBitmap,
                                   emb_2d_location_t     tLocation);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MASK_BITMAP_H */
