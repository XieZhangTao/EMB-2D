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

#ifndef EMB_2D_IMAGE_H
#define EMB_2D_IMAGE_H

/*============================ INCLUDES ======================================*/
#include "./image/emb_2d_image_dsc.h"
#include "./widget/emb_2d_widget_class.h"
#include "./core/emb_2d_style.h"

#if EMB_2D_WIDGET_ENABLE_IMAGE
#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/

typedef struct {
    emb_2d_widget_class_t     tWidgetClass;
    const emb_2d_image_dsc_t *ptImage;
    const emb_2d_image_dsc_t *ptMask;
    emb_2d_style_image_dsc_t  tImage;
    emb_2d_size_t             tRequestedSize;
} emb_2d_image_t;

/**
 * @brief  Editable image layout, source and appearance.
 */
typedef struct {
    struct {
        emb_2d_value_t     x;
        emb_2d_value_t     y;
    } pos;                                  /*!< fixed position in screen coordinates (px)        */

    struct {
        emb_2d_value_t     width;
        emb_2d_value_t     height;
    } size;                                 /*!< zero uses the image size on that axis            */

    emb_2d_align_t         align;           /*!< widget alignment inside the parent               */
    emb_2d_value_t         offsetx;         /*!< horizontal offset after alignment (px)           */
    emb_2d_value_t         offsety;         /*!< vertical offset after alignment (px)             */
    bool                   visible;         /*!< false hides the widget and its children          */

    const emb_2d_image_dsc_t *image;        /*!< borrowed image, or NULL to clear                 */
    const emb_2d_image_dsc_t *mask;         /*!< optional borrowed A1..A8 mask for color images   */

    emb_2d_color_t         color;           /*!< tint for A1..A8 images                           */
    uint8_t                opacity;         /*!< image opacity (0 to 255)                         */
    uint8_t                imageAlign;      /*!< image alignment inside the widget                */
} emb_2d_image_style_edit_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  register the image widget type and its vtable
 * @note   Called by emb_2d_init() when the image widget is enabled.
 */
extern
void emb_2d_widget_image_init(void);

/**
 * @brief  create an empty image widget
 * @param  ptParent: parent widget, or NULL for a detached widget
 * @return new widget slot, or NULL when the pool is exhausted
 * @note   Set image through emb_2d_widget_edit(). The image and optional mask
 *         must remain valid and unchanged while in use.
 * @note   Draws at the original pixel size. A fixed widget clips larger images
 *         from the top-left on any axis where the image does not fit.
 */
extern
emb_2d_widget_t *emb_2d_image_create(emb_2d_widget_t *ptParent);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_ENABLE_IMAGE */
#endif /* EMB_2D_IMAGE_H */
