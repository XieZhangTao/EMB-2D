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

#ifndef EMB_2D_WIDGET_CLASS_H
#define EMB_2D_WIDGET_CLASS_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_region.h"
#include "./core/emb_2d_position.h"
#include "./utility/emb_list.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
enum{
    EMB_2D_STATE_DEFAULT  = 0,
    EMB_2D_STATE_FOCUSED  = 1 << 0,
    EMB_2D_STATE_PRESSED  = 1 << 1,
    EMB_2D_STATE_CHECKED  = 1 << 2,
    EMB_2D_STATE_EDITED   = 1 << 3,
    EMB_2D_STATE_SCROLLED = 1 << 4,
    EMB_2D_STATE_HOVERED  = 1 << 5,
    EMB_2D_STATE_DISABLED = 1 << 6,
};
typedef uint32_t emb_2d_state_t;

enum {
    EMB_2D_CONTAINER = 0,
    EMB_2D_BUTTON    = 1,
    EMB_2D_LABEL     = 2,
    EMB_2D_IMAGE     = 3,
    EMB_2D_BAR       = 4,

    EMB_2D_TYPE_COUNT, /*!< must be <= 256 (u8WidgetType) */
};
typedef uint32_t emb_2d_widget_type_t;

typedef struct {
    void *pContext;
    const emb_2d_size_t *ptScreenPixels;
    void (*pfnInvalidate)(void *pContext, const emb_2d_region_t *ptRegion);
} emb_2d_widget_context_t;

typedef struct emb_2d_widget_class_t emb_2d_widget_class_t;
typedef union  emb_2d_widget_t       emb_2d_widget_t;

struct emb_2d_widget_class_t {
    emb_list_t                    tTreeNode;           /*!< sibling list node (lives in parent's tChildrenList) */
    emb_list_t                    tChildrenList;       /*!< head of the children linked list                    */
    emb_2d_widget_class_t        *ptParent;            /*!< direct parent; NULL for the root                    */
    emb_2d_widget_context_t      *ptContext;           /*!< render context, set on the display root             */
    emb_2d_region_t               tRegion;             /*!< screen-space layout and hit-test bounds             */
    emb_2d_region_t               tDrawBounds;         /*!< layout and paint bounds before ancestor clipping    */
    emb_2d_value_t                iOffsetX;            /*!< layout input: x shift applied after the alignment   */
    emb_2d_value_t                iOffsetY;            /*!< layout input: y shift applied after the alignment   */
    uint32_t                      u8StateMask   :  8;  /*!< widget state                                        */
    uint32_t                      u8WidgetType  :  8;  /*!< widget type                                         */
    uint32_t                      u4Align       :  4;  /*!< layout input: emb_2d_align_t inside the parent      */
    uint32_t                      bIsAligned    :  1;  /*!< true if tRegion's location follows the parent via
    u4Align + offset; false if it is a fixed position   */
    uint32_t                      bIsVisible    :  1;  /*!< false: the widget and its subtree are skipped by
    the draw pass and produce no pixels                 */
    uint32_t                      u10Reserved   : 10;  /*!< reserved for future use                             */
};

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_CLASS_H */
