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
#include "./widget/emb_2d_widget_class.h"
#include "./widget/emb_2d_widget.h"

/*============================ MACROS ========================================*/
/* Debug overlays take label slots from the same pool, so reserve one slot for
   each enabled overlay on top of the application's configured capacity. */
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
static const emb_2d_widget_vtable_t *g_ptWidgetVtables[EMB_2D_TYPE_COUNT];
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
static uint32_t s_wWidgetPoolUsed;
static uint32_t s_wWidgetPoolReserved;
#endif

/*============================ PROTOTYPES ====================================*/
static emb_2d_widget_context_t *emb_2d_widget_get_context(emb_2d_widget_class_t *ptClass);

/*============================ IMPLEMENTATION ================================*/
EMB_POOL_DEFINE(emb_2d_widget_t,
                EMB_2D_WIDGET_POOL_CAPACITY,
                emb_2d_widget_pool_index_t)

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
void emb_2d_widget_pool_reset_usage(void)
{
    s_wWidgetPoolUsed = 0;
    s_wWidgetPoolReserved = 0;
}

void emb_2d_widget_pool_note_destroy(void)
{
    s_wWidgetPoolUsed--;
}

void emb_2d_widget_pool_reserve_debug_slot(void)
{
    s_wWidgetPoolReserved++;
}

uint32_t emb_2d_widget_pool_get_used(void)
{
    return (s_wWidgetPoolUsed > s_wWidgetPoolReserved)
         ? (s_wWidgetPoolUsed - s_wWidgetPoolReserved) : 0u;
}
#endif

/**
 * @brief  initialize the shared base-class fields of an acquired widget slot
 * @param  ptWidget: slot returned by emb_2d_widget_t_acquire()
 * @param  tType:    widget type stored in u8WidgetType
 * @param  ptParent: parent widget, or NULL for a detached root widget
 */
void emb_2d_widget_class_init(emb_2d_widget_t     *ptWidget,
                              emb_2d_widget_type_t tType,
                              emb_2d_widget_t     *ptParent)
{
    emb_2d_widget_class_t *ptClass = &ptWidget->tWidgetClass;
    ptClass->ptContext = NULL;

    /* --- tree linkage ------------------------------------------------------ */
    emb_list_init(&ptClass->tTreeNode);
    emb_list_init(&ptClass->tChildrenList);
    if(NULL == ptParent)
    {
        ptClass->ptParent = NULL;
    }
    else
    {
        emb_2d_widget_class_t *ptParentClass = (emb_2d_widget_class_t *)ptParent;
        ptClass->ptParent = ptParentClass;
        emb_list_node_insert_tail(&ptClass->tTreeNode,
                                  &ptParentClass->tChildrenList);
    }

    /* --- geometry ---------------------------------------------------------- */
    ptClass->u4Align    = EMB_2D_ALIGN_TOP_LEFT;
    ptClass->iOffsetX   = 0;
    ptClass->iOffsetY   = 0;
    ptClass->bIsAligned = false;
    emb_2d_region_init(&ptClass->tRegion, 0, 0, 0, 0);

    /* --- type / state ------------------------------------------------------ */
    ptClass->u8WidgetType = (uint8_t)tType;
    ptClass->u8StateMask  = EMB_2D_STATE_DEFAULT;
    ptClass->bIsVisible   = true;

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    s_wWidgetPoolUsed++;
#endif
}

/**
 * @brief  register the vtable of a widget type
 * @param  tType:    widget type (< EMB_2D_TYPE_COUNT)
 * @param  ptVtable: static vtable of that type
 */
void emb_2d_widget_register_type(emb_2d_widget_type_t          tType,
                                 const emb_2d_widget_vtable_t *ptVtable)
{
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    emb_assert(NULL != ptVtable);
    emb_assert(NULL != ptVtable->pfnDestruct);
    emb_assert(NULL != ptVtable->pfnDraw);
    /* Re-registering the same vtable is fine; a different one is a bug. */
    emb_assert(NULL == g_ptWidgetVtables[tType] || ptVtable == g_ptWidgetVtables[tType]);

    g_ptWidgetVtables[tType] = ptVtable;
}

/**
 * @brief  get the vtable of a widget type
 * @param  tType: widget type (< EMB_2D_TYPE_COUNT)
 * @return pointer to the static vtable of that type
 */
const emb_2d_widget_vtable_t* emb_2d_widget_get_vtable(emb_2d_widget_type_t tType)
{
    emb_assert(tType < EMB_2D_TYPE_COUNT);
    const emb_2d_widget_vtable_t *ptVtable = g_ptWidgetVtables[tType];
    emb_assert(NULL != ptVtable);
    return ptVtable;
}

/**
 * @brief  mark a widget region for redraw through its owning context
 * @param  ptClass:  widget whose tree owns the region
 * @param  ptRegion: region to redraw
 */
void emb_2d_widget_invalidate(emb_2d_widget_class_t *ptClass,
                              const emb_2d_region_t *ptRegion)
{
    if(    ptRegion->tSize.iWidth <= 0
        || ptRegion->tSize.iHeight <= 0)
    {
        return;
    }

    emb_2d_widget_context_t *ptContext = emb_2d_widget_get_context(ptClass);
    if(NULL != ptContext && NULL != ptContext->pfnInvalidate)
    {
        ptContext->pfnInvalidate(ptContext->pContext, ptRegion);
    }
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
static emb_2d_widget_context_t *emb_2d_widget_get_context(emb_2d_widget_class_t *ptClass)
{
    while(NULL != ptClass && NULL == ptClass->ptContext)
    {
        ptClass = ptClass->ptParent;
    }
    return (NULL != ptClass) ? ptClass->ptContext : NULL;
}

/*============================ END ===========================================*/
