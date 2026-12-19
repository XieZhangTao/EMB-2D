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

#ifndef EMB_2D_CONTAINER_H
#define EMB_2D_CONTAINER_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_class.h"
#include "./core/emb_2d_style.h"

#if EMB_2D_WIDGET_ENABLE_CONTAINER
#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_widget_class_t         tWidgetClass; /*!< base class, must be first; casts to
                                                     emb_2d_widget_class_t* are valid    */
    emb_2d_style_background_dsc_t tBackground;  /*!< background style descriptor         */
    emb_2d_style_border_dsc_t     tBorder;      /*!< border style descriptor             */
    emb_2d_style_scrollbar_dsc_t  tScroll;      /*!< scrollbar style descriptor          */
} emb_2d_container_t;

typedef struct {
    emb_2d_location_t             pos;        /*!< fixed position in global (screen) coordinates  */
    emb_2d_size_t                 size;       /*!< width and height in pixels                     */
    emb_2d_align_t                align;      /*!< alignment inside the parent                    */
    emb_2d_value_t                offsetx;    /*!< x shift applied after the alignment            */
    emb_2d_value_t                offsety;    /*!< y shift applied after the alignment            */
    bool                          visible;    /*!< false skips the widget and its subtree         */
    emb_2d_style_background_dsc_t background; /*!< background style descriptor                    */
    emb_2d_style_border_dsc_t     border;     /*!< border style descriptor                        */
    emb_2d_style_scrollbar_dsc_t  scroll;     /*!< scrollbar style descriptor                     */
} emb_2d_container_style_edit_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  register the container widget type and its vtable
 */
extern
void emb_2d_widget_container_init(void);

/**
 * @brief  allocate and initialize a container widget
 * @param  ptParent: parent widget, or NULL for a detached root widget
 * @return pointer to the new widget's @ref emb_2d_widget_t slot, or NULL when
 *         the widget pool is exhausted
 */
extern
emb_2d_widget_t *emb_2d_container_create(emb_2d_widget_t *ptParent);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_ENABLE_CONTAINER */
#endif /* EMB_2D_CONTAINER_H */
