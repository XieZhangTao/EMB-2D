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

#ifndef EMB_POOL_H
#define EMB_POOL_H

/*============================ INCLUDES ======================================*/
#ifdef EMBEDDED_RAPID_DEVELOPMENT
#   include "emb_utils.h"
#else
#   include <stdint.h>
#   include <stddef.h>
#   include <stdbool.h>
#   include <string.h>
#endif

#ifdef   __cplusplus
extern "C" {
#endif

/*============================ MACROS ========================================*/
#ifndef emb_assert
#   define emb_assert(...)      do{}while(0)
#endif

/*============================ MACROFIED FUNCTIONS ===========================*/

/**
 * @defgroup emb_pool  Intrusive static object pool
 *
 * Usage — two macros, one header include, zero extra .c code:
 *
 *   -- in a .c --
 *
 *   EMB_POOL_DEFINE(my_obj_t, 32, uint8_t)    // <= 254 slots
 *   EMB_POOL_DEFINE(my_obj_t, 512, uint16_t)  // <= 65534 slots
 *
 *   -- in the matching .h --
 *
 *   EMB_POOL_PROTOTYPE(my_obj_t)
 *
 * The pool is backed by a file-scope static array.  Free-slot tracking uses
 * an *intrusive* singly-linked index chain: while a slot is free its first
 * sizeof(idx_type) bytes hold the index of the next free slot.  The last
 * free slot stores the sentinel value ((idx_type)~0u), i.e. all-ones for
 * the chosen type (0xFF for uint8_t, 0xFFFF for uint16_t, ...).
 *
 * Management overhead: one variable of type idx_type, regardless of pool
 * size.  pool_init, acquire and release are all O(1).
 *
 * Constraint: size < ((idx_type)~0u).  A compile-time assertion catches this
 * at build time so a misconfigured pool is a compile error, not a runtime bug.
 *
 * @{
 */

/**
 * @brief  declare (extern) the three pool functions for item_type
 *
 * Place this in a header so other translation units can call the functions
 * without seeing the pool definition.
 *
 * @param  item_type  the C type stored in the pool
 */
#define EMB_POOL_PROTOTYPE(item_type)                                          \
    extern void        item_type##_pool_init(void);                            \
    extern item_type  *item_type##_acquire(void);                              \
    extern void        item_type##_release(item_type *ptItem)

/**
 * @brief  define the static backing store and the three pool functions
 *
 * Expands to:
 *   - a static array of size items of type item_type
 *   - a static idx_type free-list head
 *   - item_type_pool_init()
 *   - item_type_acquire()
 *   - item_type_release()
 *
 * @param  item_type  the C type stored in the pool
 * @param  size       number of slots; must satisfy size < ((idx_type)~0u)
 * @param  idx_type   unsigned integer type for slot indices and the
 *                    free-list head; choose the smallest type that can
 *                    represent (size):
 *                      uint8_t  - up to 254 slots  (head: 1 byte)
 *                      uint16_t - up to 65534 slots (head: 2 bytes)
 */
#define EMB_POOL_DEFINE(item_type, size, idx_type)                             \
                                                                               \
    EMB_STATIC_ASSERT((size) < ((idx_type)~0u),                                \
        #item_type " pool: size must be < max value of idx_type");             \
                                                                               \
    static item_type  EMB_CONNECT(s_t,  item_type, Pool)[(size)];              \
    static idx_type   EMB_CONNECT(s_idx,item_type, FreeHead);                  \
                                                                               \
    void item_type##_pool_init(void)                                           \
    {                                                                          \
        for (idx_type i = 0u; i < (idx_type)((size) - 1u); i++)                \
        {                                                                      \
            *(idx_type *)&EMB_CONNECT(s_t, item_type, Pool)[i]                 \
                = (idx_type)(i + 1u);                                          \
        }                                                                      \
        *(idx_type *)&EMB_CONNECT(s_t, item_type, Pool)[(size) - 1u]           \
            = ((idx_type)~0u);                                                 \
        EMB_CONNECT(s_idx, item_type, FreeHead) = 0u;                          \
    }                                                                          \
                                                                               \
    item_type *item_type##_acquire(void)                                       \
    {                                                                          \
        if (EMB_CONNECT(s_idx, item_type, FreeHead) == ((idx_type)~0u))        \
        {                                                                      \
            return NULL;                                                       \
        }                                                                      \
        idx_type idx = EMB_CONNECT(s_idx, item_type, FreeHead);                \
        EMB_CONNECT(s_idx, item_type, FreeHead) =                              \
            *(idx_type *)&EMB_CONNECT(s_t, item_type, Pool)[idx];              \
        memset(&EMB_CONNECT(s_t, item_type, Pool)[idx], 0,                     \
               sizeof(item_type));                                             \
        return &EMB_CONNECT(s_t, item_type, Pool)[idx];                        \
    }                                                                          \
                                                                               \
    void item_type##_release(item_type *ptItem)                                \
    {                                                                          \
        emb_assert(NULL != ptItem);                                            \
        emb_assert(    ptItem >= &EMB_CONNECT(s_t, item_type, Pool)[0]         \
                    && ptItem <  &EMB_CONNECT(s_t, item_type, Pool)[(size)]);  \
        idx_type idx = (idx_type)(ptItem                                       \
                     - EMB_CONNECT(s_t, item_type, Pool));                     \
        *(idx_type *)ptItem = EMB_CONNECT(s_idx, item_type, FreeHead);         \
        EMB_CONNECT(s_idx, item_type, FreeHead) = idx;                         \
    }

/** @} */

/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_POOL_H */
