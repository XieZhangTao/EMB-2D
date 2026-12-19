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

#ifndef EMB_LIST_H
#define EMB_LIST_H

/*============================ INCLUDES ======================================*/
#ifdef EMBEDDED_RAPID_DEVELOPMENT
#   include "emb_utils.h"
#else
#   include <stdint.h>
#   include <stddef.h>
#   include <stdbool.h>
#endif

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
#ifndef EMB_LOG_INFO
#   define EMB_LOG_INFO(...)      do{}while(0)
#endif

#ifndef EMB_LOG_WARNING
#   define EMB_LOG_WARNING(...)   do{}while(0)
#endif

#ifndef emb_assert
#   define emb_assert(...)        do{}while(0)
#endif

/*============================ MACROFIED FUNCTIONS ===========================*/
/**
 * @brief Get the entry of a linked list node.
 * @param ptr Pointer to the linked list node.
 * @param type Type of the entry structure.
 * @param member Name of the member in the entry structure that points to the linked list node
 */
#define list_entry(ptr, type, member)                               \
    ((type *)((uintptr_t)(ptr) - offsetof(type, member)))

/**
 * @brief Iterate over a linked list.
 * @param pos Pointer to the current node.
 * @param list Pointer to the head of the linked list.
 * @param member Name of the member in the entry structure that points to the linked list
 */
#define list_for_each_entry(pos, list, member)                      \
    for (pos = list_entry((list)->ptNext, typeof(*pos), member);    \
         &pos->member != (list);                                    \
         pos = list_entry(pos->member.ptNext, typeof(*pos), member))
/*============================ TYPES =========================================*/
typedef struct _emb_list_t
{
    struct _emb_list_t *ptNext;
    struct _emb_list_t *ptPrev;
} emb_list_t;

/*============================ PROTOTYPES ====================================*/
static inline
void _emb_list_add(emb_list_t *ptNode, emb_list_t *ptPrev, emb_list_t *ptNext);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/** 
 * @brief Initialize a linked list.
 * @param ptList The linked list to be initialized.
 */
static inline 
void emb_list_init(emb_list_t *ptList)
{
    emb_assert(ptList != NULL);
    ptList->ptNext = ptList;
    ptList->ptPrev = ptList;
}

/** 
 * @brief Add a new node to the head of a linked list.
 * @param ptNode The new node to be added.
 * @param ptList The head of the linked list.
 */
static inline 
void emb_list_node_insert_head(emb_list_t *ptNode, emb_list_t *ptList)
{
    emb_assert(ptNode != NULL && ptList != NULL);
    _emb_list_add(ptNode, ptList, ptList->ptNext);
    EMB_LOG_INFO(
        LIST,
        "node address:%p",
        ptNode
    );
}

/** 
 * @brief Add a new node to the tail of a linked list.
 * @param ptNode The new node to be added.
 * @param ptList The head of the linked list.
 */
static inline 
void emb_list_node_insert_tail(emb_list_t *ptNode, emb_list_t *ptList)
{
    emb_assert(ptNode != NULL && ptList != NULL);
    _emb_list_add(ptNode, ptList->ptPrev, ptList);
    EMB_LOG_INFO(
        LIST,
        "node address:%p",
        ptNode
    );
}

/** 
 * @brief Delete a node from a linked list.
 * @param ptNode The node to be deleted.
 */
static inline 
void emb_list_node_delete(emb_list_t *ptNode)
{
    emb_assert(ptNode != NULL);
    ptNode->ptPrev->ptNext = ptNode->ptNext;
    ptNode->ptNext->ptPrev = ptNode->ptPrev;
    ptNode->ptNext = ptNode;
    ptNode->ptPrev = ptNode;
    EMB_LOG_INFO(
        LIST,
        "node address:%p",
        ptNode
    );
}

/**
 * @brief Move a node to the tail of a linked list.
 * @param ptNode The node to be moved.
 * @param ptList The head of the linked list.
 */
static inline
void emb_list_node_move_to_tail(emb_list_t *ptNode, emb_list_t *ptList)
{
    emb_assert(ptNode != NULL && ptList != NULL);
    emb_list_node_delete(ptNode);
    emb_list_node_insert_tail(ptNode, ptList);
}

/**
 * @brief Move a node to the head of a linked list.
 * @param ptNode The node to be moved.
 * @param ptList The head of the linked list.
 */
static inline
void emb_list_node_move_to_head(emb_list_t *ptNode, emb_list_t *ptList)
{
    emb_assert(ptNode != NULL && ptList != NULL);
    emb_list_node_delete(ptNode);
    emb_list_node_insert_head(ptNode, ptList);
}

/** 
 * @brief Remove all nodes from a linked list.
 * @param ptList The linked list to be cleaned.
 */
static inline 
void emb_list_clean(emb_list_t *ptList)
{
    emb_list_init(ptList);
}

/** 
 * @brief Check if a linked list is empty.
 * @param ptList The linked list to be checked.
 * @return true if the linked list is empty, false otherwise.
 */
static inline 
bool emb_list_is_empty(const emb_list_t *ptList)
{
    emb_assert(ptList != NULL);
    bool bIsEmpty = (ptList->ptNext == ptList);
    EMB_LOG_INFO(
        LIST,
        "%s",
        bIsEmpty ? "list is empty" : "list is not empty"
    );
    return bIsEmpty;
}

/** 
 * @brief Check if a node is the last node of a linked list.
 * @param ptNode The node to be checked.
 * @param ptList The linked list to be checked.
 * @return true if the node is the last node of the linked list, false otherwise.
 */
static inline 
bool emb_list_node_is_last(const emb_list_t *ptNode, const emb_list_t *ptList)
{
    emb_assert(ptNode != NULL && ptList != NULL);
    bool bIsLast = (ptNode->ptNext == ptList);
    EMB_LOG_INFO(
        LIST,
        "%s",
        bIsLast ? "node is last" : "node is not last"
    );
    return bIsLast;
}

/**
 * @brief Add a new node to a linked list.
 * @param ptNode The new node to be added.
 * @param ptPrev The previous node of the new node.
 * @param ptNext The next node of the new node.
 */
static inline
void _emb_list_add(emb_list_t *ptNode, emb_list_t *ptPrev, emb_list_t *ptNext)
{
    ptPrev->ptNext = ptNode;
    ptNode->ptPrev = ptPrev;
    ptNode->ptNext = ptNext;
    ptNext->ptPrev = ptNode;
}
/*=============================== END ========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_LIST_H */
