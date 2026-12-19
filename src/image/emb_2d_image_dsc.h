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

#ifndef EMB_2D_IMAGE_DSC_H
#define EMB_2D_IMAGE_DSC_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_region.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef enum {
    EMB_2D_IMAGE_A1         = 0x01,
    EMB_2D_IMAGE_A2         = 0x02,
    EMB_2D_IMAGE_A4         = 0x04,
    EMB_2D_IMAGE_A8         = 0x08,
    EMB_2D_IMAGE_I1         = 0x11,
    EMB_2D_IMAGE_I2         = 0x12,
    EMB_2D_IMAGE_I4         = 0x14,
    EMB_2D_IMAGE_I8         = 0x18,
    EMB_2D_IMAGE_RGB565     = 0x20,
    EMB_2D_IMAGE_RGB565_KEY = 0x21,
    EMB_2D_IMAGE_RGB888     = 0x28,
    EMB_2D_IMAGE_ARGB8888   = 0x30,
} emb_2d_image_format_t;

typedef struct {
    const void            *pvData;
    const uint32_t        *pwPalette;      /*!< indexed images only, entries in 0xAARRGGBB order  */
    uint32_t               wColorKey;      /*!< EMB_2D_IMAGE_RGB565_KEY only, as stored in pvData */
    emb_2d_size_t          tSize;
    emb_2d_image_format_t  chFormat;
    uint16_t               hwPaletteCount; /*!< number of valid entries, at most 1 << index bits  */
} emb_2d_image_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_IMAGE_DSC_H */
