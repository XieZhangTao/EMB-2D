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

#ifndef EMB_2D_WIDGET_H
#define EMB_2D_WIDGET_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_class.h"
#include "./widget/emb_2d_widget_layout.h"
#include "./widget/emb_2d_widget_sugar.h"

#if EMB_2D_WIDGET_ENABLE_CONTAINER
#   include "./widget/emb_2d_container.h"
#endif

#if EMB_2D_WIDGET_ENABLE_BAR
#   include "./widget/emb_2d_bar.h"
#endif

#if EMB_2D_WIDGET_ENABLE_LABEL
#   include "./widget/emb_2d_label.h"
#endif

#if EMB_2D_WIDGET_ENABLE_IMAGE
#   include "./widget/emb_2d_image.h"
#endif

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
union emb_2d_widget_t {
    emb_2d_widget_class_t  tWidgetClass;

#if EMB_2D_WIDGET_ENABLE_CONTAINER
    emb_2d_container_t     tContainer;
#endif

#if EMB_2D_WIDGET_ENABLE_BAR
    emb_2d_bar_t           tBar;
#endif

#if EMB_2D_WIDGET_ENABLE_LABEL
    emb_2d_label_t         tLabel;
#endif

#if EMB_2D_WIDGET_ENABLE_IMAGE
    emb_2d_image_t         tImage;
#endif
};

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  delete a widget and its entire subtree (post-order)
 * @param  ptWidget: widget to delete
 */
extern
void emb_2d_widget_delete(emb_2d_widget_t *ptWidget);

/**
 * @brief  mount a widget subtree under a display root
 * @param  ptWidget: widget subtree to mount
 * @param  ptRoot:   root widget to mount under
 * @return true when the widget ends up under the root; false for invalid input
 * @note   A widget that already has a parent is re-parented to the root. Its
 *         size, fixed position, alignment and style are preserved. An aligned
 *         widget is positioned against the new root. A widget created with a
 *         NULL parent starts at (0, 0) with no size. Use
 *         emb_2d_container_create() with an explicit parent when the widget is
 *         meant to live deeper in the tree.
 */
extern
bool emb_2d_widget_attach_to_root(emb_2d_widget_t *ptWidget,
                                  emb_2d_widget_t *ptRoot);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_H */
