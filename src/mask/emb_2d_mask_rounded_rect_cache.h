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

#ifndef EMB_2D_MASK_ROUNDED_RECT_CACHE_H
#define EMB_2D_MASK_ROUNDED_RECT_CACHE_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_type.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_value_t iFirstX;      /*!< first nonzero column                  */
    emb_2d_value_t iLength;      /*!< number of partial coverage values     */
    uint32_t       wValueOffset; /*!< offset into the packed coverage table */
} emb_2d_mask_round_row_t;

typedef struct {
    emb_2d_value_t                 iMaxRadius;      /*!< largest cached radius */
    const uint32_t                *pwRadiusOffsets; /*!< row offset per radius */
    const emb_2d_mask_round_row_t *ptRows;          /*!< cached corner rows    */
    const uint8_t                 *pchValues;       /*!< packed A8 values      */
} emb_2d_mask_round_cache_t;

/*============================ GLOBAL VARIABLES ==============================*/
extern const emb_2d_mask_round_cache_t emb_2d_mask_default_round_cache;

/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_MASK_ROUNDED_RECT_CACHE_H */
