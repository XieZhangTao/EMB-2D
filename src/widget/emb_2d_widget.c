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
#include "./widget/emb_2d_widget.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  delete a widget and its entire subtree (post-order)
 * @param  ptWidget: widget to delete
 */
void emb_2d_widget_delete(emb_2d_widget_t *ptWidget)
{
    emb_assert(NULL != ptWidget);

    /* widget_t* and widget_class_t* are the same address (first member). */
    emb_2d_widget_class_t *ptRoot = (emb_2d_widget_class_t *)ptWidget;
    emb_2d_widget_invalidate(ptRoot, &ptRoot->tRegion);
    /* Save this before the destructor returns the root slot to the pool. */
    emb_2d_widget_class_t *ptCurrent = ptRoot;

    while(true)
    {
        /* Descend to the deepest first child. */
        while(!emb_list_is_empty(&ptCurrent->tChildrenList))
        {
            ptCurrent = list_entry(ptCurrent->tChildrenList.ptNext,
                                   emb_2d_widget_class_t,
                                   tTreeNode);
        }

        /* ptCurrent is a leaf — destruct it.
           Save the parent and sibling before pfnDestruct() poisons the slot. */
        emb_2d_widget_class_t *ptParent      = ptCurrent->ptParent;
        emb_list_t            *ptNextSibling = ptCurrent->tTreeNode.ptNext;
        bool                   bIsRoot       = ptCurrent == ptRoot;

        emb_list_node_delete(&ptCurrent->tTreeNode);

        /* Dispatch to the type-specific destructor (releases slot to pool). */
        emb_2d_widget_t *ptSlot = (emb_2d_widget_t *)ptCurrent;
        emb_2d_widget_get_vtable(ptCurrent->u8WidgetType)->pfnDestruct(ptSlot);
#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
        emb_2d_widget_pool_note_destroy();
#endif

        /* Finished the whole subtree. */
        if(bIsRoot)
        {
            break;
        }

        /* Continue with the next sibling, or back to the parent if this was
           the last child. */
        if(!emb_list_is_empty(&ptParent->tChildrenList))
        {
            ptCurrent = list_entry(ptNextSibling,
                                   emb_2d_widget_class_t,
                                   tTreeNode);
        }
        else
        {
            ptCurrent = ptParent;
        }
    }
}

/**
 * @brief  mount a widget subtree under a display root
 * @param  ptWidget: widget subtree to mount
 * @param  ptRootWidget: root widget to mount under
 * @return true when the widget ends up under the root; false for invalid input
 */
bool emb_2d_widget_attach_to_root(emb_2d_widget_t *ptWidget,
                                  emb_2d_widget_t *ptRootWidget)
{
    emb_assert(NULL != ptWidget && NULL != ptRootWidget);
    if(NULL == ptWidget || NULL == ptRootWidget)
    {
        return false;
    }

    emb_2d_widget_class_t *ptClass = (emb_2d_widget_class_t *)ptWidget;
    emb_2d_widget_class_t *ptRoot  = (emb_2d_widget_class_t *)ptRootWidget;

    if(NULL == ptRoot->ptContext)
    {
        return false;
    }

    /* Mounting the root onto itself, or a widget already under this root,
       needs no work. */
    if(ptClass == ptRoot || ptClass->ptParent == ptRoot)
    {
        return true;
    }

    /* Re-parent: invalidate the old location before leaving its tree. */
    emb_2d_widget_invalidate(ptClass, &ptClass->tRegion);
    ptClass->ptContext = NULL;
    emb_list_node_delete(&ptClass->tTreeNode);
    ptClass->ptParent = ptRoot;
    emb_list_node_insert_tail(&ptClass->tTreeNode, &ptRoot->tChildrenList);

    /* An aligned widget keeps its alignment settings but is positioned
       against the new root. */
    if(ptClass->bIsAligned)
    {
        ptClass->bIsAligned = false;
        emb_2d_widget_align(ptWidget,
                            (emb_2d_align_t)ptClass->u4Align,
                            ptClass->iOffsetX,
                            ptClass->iOffsetY);
    }

    /* Keep its size and fixed position; aligned widgets now use the new root. */
    emb_2d_widget_invalidate(ptClass, &ptClass->tRegion);
    emb_2d_widget_invalidate(ptRoot, &ptRoot->tRegion);

    return true;
}

/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
