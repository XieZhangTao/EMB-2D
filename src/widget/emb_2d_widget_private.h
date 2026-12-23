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

#ifndef EMB_2D_WIDGET_PRIVATE_H
#define EMB_2D_WIDGET_PRIVATE_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget.h"
#include "./core/emb_2d_surface.h"
#include "./utility/emb_pool.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/**
 * @brief  operations implemented by each concrete widget type
 * @note   Each widget type owns one static table. The size resolver is optional
 *         for widgets that do not support automatic dimensions.
 */
typedef struct {
    /*!< draw into a clipped surface           */
    void (*pfnDraw)(emb_2d_widget_t *ptWidget, emb_2d_surface_t *ptSurface);
    /** Resolve zero dimensions in place and return true if either axis changed sizing mode. */
    bool (*pfnResolveSize)(emb_2d_widget_t *ptWidget, emb_2d_size_t *ptSize);
    /*!< copy current fields into an edit      */
    void (*pfnStyleEditBegin)(emb_2d_widget_t *ptWidget, void *pEdit);
    /*!< apply an edit and update paint bounds */
    void (*pfnStyleEditCommit)(emb_2d_widget_t *ptWidget, const void *pEdit);
} emb_2d_widget_vtable_t;

/**
 * @brief  resolved changes submitted by a concrete widget's edit function
 * @note   tDrawMargin extends the layout region to cover paint outside it.
 */
typedef struct {
    emb_2d_location_t      tPosition;      /*!< fixed position in screen coordinates (px)         */
    emb_2d_size_t          tSize;          /*!< requested size before automatic sizing            */
    emb_2d_align_t         tAlign;         /*!< alignment inside the parent                       */
    emb_2d_value_t         iOffsetX;       /*!< horizontal offset after alignment (px)            */
    emb_2d_value_t         iOffsetY;       /*!< vertical offset after alignment (px)              */
    bool                   bVisible;       /*!< requested visibility after the edit               */
    bool                   bPaintChanged;  /*!< style changes require a full repaint              */
    emb_2d_region_margin_t tDrawMargin;    /*!< paint extent outside the layout rectangle         */
} emb_2d_widget_style_change_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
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

/**
 * @brief  register the vtable for a widget type
 * @param  tType:    widget type to initialize
 * @param  ptVtable: vtable for the widget type
 */
extern
void emb_2d_widget_register_type(      emb_2d_widget_type_t    tType,
                                 const emb_2d_widget_vtable_t *ptVtable);

/**
 * @brief  initialize the fixed widget pool
 * @note   Called once during engine initialization.
 */
extern
void emb_2d_widget_pool_init(void);

/**
 * @brief  acquire and initialize a widget of the requested type
 * @param  tType:    concrete widget type, registered by emb_2d_widget_register_type()
 * @param  ptParent: parent widget, or NULL for a detached widget
 * @return initialized widget, or NULL when the pool is full
 */
extern
emb_2d_widget_t *emb_2d_widget_allocate(emb_2d_widget_type_t  tType,
                                        emb_2d_widget_t      *ptParent);

/**
 * @brief  return a widget slot to the fixed pool
 * @param  ptWidget: widget slot to release
 */
extern
void emb_2d_widget_release(emb_2d_widget_t *ptWidget);

/**
 * @brief  draw a widget through its ancestor and surface clips
 * @param  ptClass:  widget to draw
 * @param  ptSurface: destination surface in screen coordinates
 */
extern
void emb_2d_widget_draw(      emb_2d_widget_class_t *ptClass, 
                        const emb_2d_surface_t      *ptSurface);

/**
 * @brief  resolve automatic dimensions for the concrete widget type
 * @param  ptWidget: widget whose size is being resolved
 * @param  ptSize:   requested dimensions, updated in place
 * @return true when the automatic or fixed sizing mode changed
 */
extern
bool emb_2d_widget_resolve_size(emb_2d_widget_t *ptWidget,
                                emb_2d_size_t   *ptSize);

/**
 * @brief  apply layout, visibility, paint bounds, and damage from one edit
 * @param  ptWidget: widget receiving the edit
 * @param  ptChange: resolved layout and paint changes
 * @return true when the caller may submit a partial repaint
 */
extern
bool emb_2d_widget_commit_style(      emb_2d_widget_t              *ptWidget,
                                const emb_2d_widget_style_change_t *ptChange);

/**
 * @brief  submit a screen-space region for repaint
 * @param  ptClass:  widget whose ancestors define the visible clip
 * @param  ptRegion: screen-space region to invalidate
 */
extern
void emb_2d_widget_invalidate_region(const emb_2d_widget_class_t *ptClass,
                                     const emb_2d_region_t       *ptRegion);

/**
 * @brief  find the next widget in a subtree's pre-order traversal
 * @param  ptRoot:         subtree root, which is never returned
 * @param  ptCurrent:      current widget
 * @param  bEnterChildren: whether to visit the current widget's children
 * @return next widget, or NULL at the end of the subtree
 */
extern
emb_2d_widget_class_t *emb_2d_widget_tree_next_preorder(emb_2d_widget_class_t *ptRoot,
                                                        emb_2d_widget_class_t *ptCurrent,
                                                        bool                   bEnterChildren);

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
/** Exclude a debug overlay slot from the application widget count. */
extern
void emb_2d_widget_pool_reserve_debug_slot(void);

/** @return the number of allocated application widget slots */
extern
uint32_t emb_2d_widget_pool_get_used(void);
#endif

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_PRIVATE_H */
