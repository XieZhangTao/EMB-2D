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

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_private.h"
#include "./layout/emb_2d_widget_layout.h"
#include "./utility/emb_pool.h"

/*============================ MACROS ========================================*/
/* Reserve one pool slot for each enabled debug overlay. */
#define EMB_2D_WIDGET_POOL_CAPACITY                                           \
    (EMB_2D_WIDGET_POOL_SIZE                                                  \
   + EMB_2D_DEBUG_SHOW_FPS                                                    \
   + EMB_2D_DEBUG_SHOW_WIDGET_POOL)

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
#if EMB_2D_WIDGET_POOL_CAPACITY <= 254
typedef uint8_t emb_2d_widget_pool_index_t;
#elif EMB_2D_WIDGET_POOL_CAPACITY <= 65534
typedef uint16_t emb_2d_widget_pool_index_t;
#else
typedef uint32_t emb_2d_widget_pool_index_t;
#endif

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
static const emb_2d_widget_vtable_t *s_ptWidgetVtables[EMB_2D_TYPE_COUNT];
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
static uint32_t s_wWidgetPoolUsed;
static uint32_t s_wWidgetPoolReserved;
#endif

/*============================ PROTOTYPES ====================================*/
static bool emb_2d_widget_clip_to_ancestors(const emb_2d_widget_class_t *ptClass,
                                                  emb_2d_region_t       *ptBounds);

/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  static pool of @ref emb_2d_widget_t — O(1) acquire / release,
 *         zero per-slot overhead.  Capacity: @c EMB_2D_WIDGET_POOL_SIZE
 *         plus one slot per enabled debug overlay.
 *
 *   emb_2d_widget_t_pool_init()   — call once at startup
 *   emb_2d_widget_t_acquire()     — returns a free slot or NULL
 *   emb_2d_widget_t_release(ptr)  — returns the slot to the pool
 */
EMB_POOL_DEFINE(emb_2d_widget_t,
                EMB_2D_WIDGET_POOL_CAPACITY,
                emb_2d_widget_pool_index_t)

/**
 * @brief  register the vtable for a widget type
 * @param  tType:    widget type to initialize
 * @param  ptVtable: vtable for the widget type
 */
void emb_2d_widget_register_type(      emb_2d_widget_type_t    tType,
                                 const emb_2d_widget_vtable_t *ptVtable)
{
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    emb_assert(NULL != ptVtable);
    emb_assert(    NULL != ptVtable->pfnDraw
                && NULL != ptVtable->pfnStyleEditBegin
                && NULL != ptVtable->pfnStyleEditCommit);
    s_ptWidgetVtables[tType] = ptVtable;
}

/**
 * @brief  initialize the widget pool
 * @note   Called once during engine initialization.
 */
void emb_2d_widget_pool_init(void)
{
    emb_2d_widget_t_pool_init();
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    s_wWidgetPoolUsed = 0;
    s_wWidgetPoolReserved = 0;
#endif
}

/**
 * @brief  allocate and initialize a widget of the requested type
 * @param  tType:    concrete widget type, registered by emb_2d_widget_register_type()
 * @param  ptParent: parent widget, or NULL for a detached widget
 * @return initialized widget, or NULL when the pool is full
 */
emb_2d_widget_t *emb_2d_widget_allocate(emb_2d_widget_type_t  tType,
                                        emb_2d_widget_t      *ptParent)
{
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    emb_assert(NULL != s_ptWidgetVtables[tType]);

    emb_2d_widget_t *ptWidget = emb_2d_widget_t_acquire();
    if(NULL == ptWidget)
    {
        return NULL;
    }

    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;

    /* A detached widget has no render context until attached to a screen. */
    ptClass->ptContext = NULL;

    /* Initialize the node and child list before linking into the parent. */
    emb_list_init(&ptClass->tTreeNode);
    emb_list_init(&ptClass->tChildrenList);
    ptClass->ptParent = (emb_2d_widget_class_t *)ptParent;
    if(NULL != ptParent)
    {
        emb_list_node_insert_tail(&ptClass->tTreeNode,
                                  &ptClass->ptParent->tChildrenList);
    }

    /* Widgets start at the origin with an empty layout and paint region. */
    ptClass->u4Align    = EMB_2D_ALIGN_TOP_LEFT;
    ptClass->iOffsetX   = 0;
    ptClass->iOffsetY   = 0;
    ptClass->bIsAligned = false;
    emb_2d_region_init(&ptClass->tRegion, 0, 0, 0, 0);
    ptClass->tDrawBounds = ptClass->tRegion;

    /* The caller selects the concrete type before initializing its fields. */
    ptClass->u8WidgetType = (uint8_t)tType;
    ptClass->u8StateMask  = EMB_2D_STATE_DEFAULT;
    ptClass->bIsVisible   = true;

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    s_wWidgetPoolUsed++;
#endif
    return ptWidget;
}

/**
 * @brief  release a widget slot back to the pool
 * @param  ptWidget: widget slot to release
 */
void emb_2d_widget_release(emb_2d_widget_t *ptWidget)
{
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    s_wWidgetPoolUsed--;
#endif
    emb_2d_widget_t_release(ptWidget);
}

/**
 * @brief  copy a widget's current style into its edit buffer
 * @param  ptWidget: widget to copy from
 * @param  pEdit:    destination style edit buffer
 */
void emb_2d_widget_edit_begin(emb_2d_widget_t *ptWidget, void *pEdit)
{
    emb_2d_widget_type_t tType = ptWidget->tWidgetClass.u8WidgetType;
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    const emb_2d_widget_vtable_t *ptVtable = s_ptWidgetVtables[tType];
    emb_assert(NULL != ptVtable);
    ptVtable->pfnStyleEditBegin(ptWidget, pEdit);
}

/**
 * @brief  commit style values from an edit buffer
 * @param  ptWidget: widget to update
 * @param  pEdit:    source style edit buffer
 */
void emb_2d_widget_edit_commit(emb_2d_widget_t *ptWidget, const void *pEdit)
{
    emb_2d_widget_type_t tType = ptWidget->tWidgetClass.u8WidgetType;
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    const emb_2d_widget_vtable_t *ptVtable = s_ptWidgetVtables[tType];
    emb_assert(NULL != ptVtable);
    ptVtable->pfnStyleEditCommit(ptWidget, pEdit);
}

/**
 * @brief  draw a widget through its ancestor and surface clips
 * @param  ptClass:  widget to draw
 * @param  ptSurface: destination surface in screen coordinates
 */
void emb_2d_widget_draw(      emb_2d_widget_class_t *ptClass,
                        const emb_2d_surface_t      *ptSurface)
{
    emb_2d_region_t tClip = ptClass->tDrawBounds;
    emb_2d_surface_t tView;
    if(    !emb_2d_widget_clip_to_ancestors(ptClass, &tClip)
        || !emb_2d_surface_clip(ptSurface, &tClip, &tView))
    {
        return;
    }
    emb_assert(ptClass->u8WidgetType < EMB_2D_TYPE_COUNT);
    const emb_2d_widget_vtable_t *ptVtable = s_ptWidgetVtables[ptClass->u8WidgetType];
    emb_assert(NULL != ptVtable);
    ptVtable->pfnDraw((emb_2d_widget_t *)ptClass, &tView);
}

/**
 * @brief  resolve automatic dimensions for the concrete widget type
 * @param  ptWidget: widget whose size is being resolved
 * @param  ptSize:   requested dimensions, updated in place
 * @return true when the automatic or fixed sizing mode changed
 */
bool emb_2d_widget_resolve_size(emb_2d_widget_t *ptWidget, emb_2d_size_t *ptSize)
{
    emb_2d_widget_type_t tType = ptWidget->tWidgetClass.u8WidgetType;
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    const emb_2d_widget_vtable_t *ptTable = s_ptWidgetVtables[tType];
    emb_assert(NULL != ptTable);
    if(NULL == ptTable->pfnResolveSize)
    {
        return false;
    }
    return ptTable->pfnResolveSize(ptWidget, ptSize);
}

/**
 * @brief  apply layout, visibility, paint bounds, and damage from one edit
 * @param  ptWidget: widget receiving the edit
 * @param  ptChange: resolved layout and paint changes
 * @return true when the caller may submit a partial repaint
 */
bool emb_2d_widget_commit_style(      emb_2d_widget_t              *ptWidget,
                                const emb_2d_widget_style_change_t *ptChange)
{
    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    emb_2d_region_t tOldDrawBounds = ptClass->tDrawBounds;
    bool bWasVisible = ptClass->bIsVisible;
    bool bLayoutChanged = emb_2d_widget_layout_apply(ptWidget, ptChange->tPosition,
                                                     ptChange->tSize, ptChange->tAlign,
                                                     ptChange->iOffsetX, ptChange->iOffsetY);
    ptClass->bIsVisible = ptChange->bVisible;

    ptClass->tDrawBounds = ptClass->tRegion;
    if(    ptClass->tRegion.tSize.iWidth > 0
        && ptClass->tRegion.tSize.iHeight > 0)
    {
        ptClass->tDrawBounds = emb_2d_region_expand(ptClass->tRegion, ptChange->tDrawMargin);
    }

    bool bDrawBoundsChanged =    tOldDrawBounds.tLocation.iX != ptClass->tDrawBounds.tLocation.iX
                              || tOldDrawBounds.tLocation.iY != ptClass->tDrawBounds.tLocation.iY
                              || tOldDrawBounds.tSize.iWidth  != ptClass->tDrawBounds.tSize.iWidth
                              || tOldDrawBounds.tSize.iHeight != ptClass->tDrawBounds.tSize.iHeight;

    if(bLayoutChanged || ptChange->bPaintChanged || bDrawBoundsChanged)
    {
        if(    bWasVisible
            && (!ptClass->bIsVisible
                || !emb_2d_region_contains(&ptClass->tDrawBounds, &tOldDrawBounds)))
        {
            emb_2d_widget_invalidate_region(ptClass, &tOldDrawBounds);
            if(emb_2d_region_contains(&tOldDrawBounds, &ptClass->tDrawBounds))
            {
                return false;
            }
        }
        if(ptClass->bIsVisible)
        {
            emb_2d_widget_invalidate_region(ptClass, &ptClass->tDrawBounds);
        }
        return false;
    }

    if(bWasVisible != ptClass->bIsVisible)
    {
        emb_2d_widget_invalidate_region(ptClass, &ptClass->tDrawBounds);
        return false;
    }
    return ptClass->bIsVisible && ptClass->tRegion.tSize.iWidth > 0
                               && ptClass->tRegion.tSize.iHeight > 0;
}

/* Widget tree traversal. */
/**
 * @brief  find the next widget in a subtree's pre-order traversal
 * @param  ptRoot:         subtree root, which is never returned
 * @param  ptCurrent:      current widget
 * @param  bEnterChildren: whether to visit the current widget's children
 * @return next widget, or NULL at the end of the subtree
 * @note   Set bEnterChildren to false to continue after the current subtree.
 */
emb_2d_widget_class_t *emb_2d_widget_tree_next_preorder(emb_2d_widget_class_t *ptRoot,
                                                        emb_2d_widget_class_t *ptCurrent,
                                                        bool                   bEnterChildren)
{
    if(bEnterChildren && !emb_list_is_empty(&ptCurrent->tChildrenList))
    {
        return list_entry(ptCurrent->tChildrenList.ptNext,
                          emb_2d_widget_class_t,
                          tTreeNode);
    }

    /* Climb until a widget has a next sibling or the root is reached. */
    while(ptCurrent != ptRoot)
    {
        emb_list_t *ptNextNode = ptCurrent->tTreeNode.ptNext;

        if(ptNextNode != &ptCurrent->ptParent->tChildrenList)
        {
            return list_entry(ptNextNode, emb_2d_widget_class_t, tTreeNode);
        }
        ptCurrent = ptCurrent->ptParent;
    }

    return NULL;
}

/**
 * @brief  submit a screen-space region for repaint
 * @param  ptClass:  widget whose ancestors define the visible clip
 * @param  ptRegion: screen-space region to invalidate
 */
void emb_2d_widget_invalidate_region(const emb_2d_widget_class_t *ptClass,
                                     const emb_2d_region_t       *ptRegion)
{
    emb_2d_region_t tBounds = *ptRegion;
    if(    tBounds.tSize.iWidth <= 0 || tBounds.tSize.iHeight <= 0
        || !emb_2d_widget_clip_to_ancestors(ptClass, &tBounds))
    {
        return;
    }

    while(NULL == ptClass->ptContext && NULL != ptClass->ptParent)
    {
        ptClass = ptClass->ptParent;
    }
    const emb_2d_widget_context_t *ptContext = ptClass->ptContext;
    if(NULL != ptContext && NULL != ptContext->pfnInvalidate)
    {
        ptContext->pfnInvalidate(ptContext->pContext, &tBounds);
    }
}

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
/**
 * @brief  reserve a widget slot for a debug overlay
 */
void emb_2d_widget_pool_reserve_debug_slot(void)
{
    s_wWidgetPoolReserved++;
}

/**
 * @brief  get the number of allocated application widget slots
 * @return application widget count, excluding reserved debug slots
 */
uint32_t emb_2d_widget_pool_get_used(void)
{
    return (s_wWidgetPoolUsed > s_wWidgetPoolReserved)
         ? (s_wWidgetPoolUsed - s_wWidgetPoolReserved) : 0u;
}
#endif

/*============================ LOCAL IMPLEMENTATION ==========================*/
/**
 * @brief  clip paint bounds to every visible ancestor's layout region
 * @param  ptClass:  widget whose ancestors define the clip
 * @param  ptBounds: screen-space bounds, clipped in place
 * @return false when an ancestor is hidden or clips the region away
 * @note   Ancestor outlines do not enlarge the region available to children.
 */
static bool emb_2d_widget_clip_to_ancestors(const emb_2d_widget_class_t *ptClass,
                                            emb_2d_region_t             *ptBounds)
{
    for(const emb_2d_widget_class_t *ptParent = ptClass->ptParent;
        NULL != ptParent;
        ptParent = ptParent->ptParent)
    {
        if(    !ptParent->bIsVisible
            || !emb_2d_region_intersect(ptBounds, &ptParent->tRegion, ptBounds))
        {
            return false;
        }
    }
    return true;
}

/*============================ END ===========================================*/
