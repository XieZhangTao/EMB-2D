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
#include "./core/emb_2d_surface.h"
#include "./utility/emb_list.h"
#include "./utility/emb_pool.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
enum{
    EMB_2D_STATE_DEFAULT  = 1 << 0,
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

/**
 * @brief  per-type virtual-function table
 *
 * Each concrete widget type owns one static (read-only) instance of this
 * struct and registers it with emb_2d_widget_register_type() during engine
 * initialization. widget_delete() and the draw pass look it up through
 * emb_2d_widget_get_vtable() using u8WidgetType, so a widget instance does not
 * store a vtable pointer and no switch on the type is needed.
 *
 * Rules for implementors:
 *   - pfnDestruct     Releases every type-private resource (such as style
 *                     descriptors), then calls emb_2d_widget_t_release().
 *                     Leave child cleanup to widget_delete().
 *   - pfnDraw         Draws the widget onto the supplied surface. Required for
 *                     widgets that enter the draw pass.
 *   - pfnStyleEditBegin  Prepares a style-editing context for the widget.
 *   - pfnStyleEditCommit Applies the caller's edits to the widget.
 */
typedef struct {
    void (*pfnDestruct)(emb_2d_widget_t *ptWidget);
    void (*pfnDraw)    (emb_2d_widget_t *ptWidget, emb_2d_surface_t *ptSurface);
    void (*pfnStyleEditBegin) (emb_2d_widget_t *ptWidget, void *pEdit);
    void (*pfnStyleEditCommit)(emb_2d_widget_t *ptWidget, const void *pEdit);
} emb_2d_widget_vtable_t;

struct emb_2d_widget_class_t {
    emb_list_t                    tTreeNode;           /*!< sibling list node (lives in parent's tChildrenList) */
    emb_list_t                    tChildrenList;       /*!< head of the children linked list                    */
    emb_2d_widget_class_t        *ptParent;            /*!< direct parent; NULL for the root                    */
    emb_2d_widget_context_t      *ptContext;           /*!< render context, set on the display root              */
    emb_2d_region_t               tRegion;             /*!< RESOLVED bounding box in global (screen) coordinates;
                                                            the only rectangle that draw / dirty / hit-test use.
                                                            Never write the location directly: go through the
                                                            emb_2d_widget_set_*() functions so it stays in sync
                                                            with the layout inputs below                        */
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
/**
 * @brief  initialize the shared base-class fields of an acquired widget slot
 * @param  ptWidget: slot returned by emb_2d_widget_t_acquire()
 * @param  tType:    widget type stored in u8WidgetType
 * @param  ptParent: parent widget, or NULL for a detached root widget
 * @note   Concrete widget constructors call this first, then set their own
 *         style and type-private fields.
 */
extern
void emb_2d_widget_class_init(emb_2d_widget_t     *ptWidget,
                              emb_2d_widget_type_t tType,
                              emb_2d_widget_t     *ptParent);

/**
 * @brief  static pool of @ref emb_2d_widget_t — O(1) acquire / release,
 *         zero per-slot overhead.  Capacity: @c EMB_2D_WIDGET_POOL_SIZE
 *         plus one slot per enabled debug overlay.
 *
 *   emb_2d_widget_t_pool_init()   — call once at startup
 *   emb_2d_widget_t_acquire()     — returns a free slot or NULL
 *   emb_2d_widget_t_release(ptr)  — returns the slot to the pool
 */
EMB_POOL_PROTOTYPE(emb_2d_widget_t);

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
/** Reset the usage statistics after the pool has been initialized. */
extern
void emb_2d_widget_pool_reset_usage(void);

/** Account for a widget slot destroyed by emb_2d_widget_delete(). */
extern
void emb_2d_widget_pool_note_destroy(void);

/** Exclude a slot occupied by a debug overlay from the application count. */
extern
void emb_2d_widget_pool_reserve_debug_slot(void);

/** Number of allocated application slots, including detached widgets. */
extern
uint32_t emb_2d_widget_pool_get_used(void);
#endif

/**
 * @brief  register the vtable of a widget type
 * @param  tType:    widget type (< EMB_2D_TYPE_COUNT)
 * @param  ptVtable: static vtable of that type
 */
extern
void emb_2d_widget_register_type(emb_2d_widget_type_t          tType,
                                 const emb_2d_widget_vtable_t *ptVtable);

/**
 * @brief  get the vtable of a widget type
 * @param  tType: widget type (< EMB_2D_TYPE_COUNT)
 * @return pointer to the static vtable of that type
 */
extern
const emb_2d_widget_vtable_t* emb_2d_widget_get_vtable(emb_2d_widget_type_t tType);

/**
 * @brief  mark a widget region for redraw through its owning context
 * @param  ptClass:  widget whose tree owns the region
 * @param  ptRegion: region to redraw
 */
extern
void emb_2d_widget_invalidate(emb_2d_widget_class_t *ptClass,
                              const emb_2d_region_t *ptRegion);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_CLASS_H */
