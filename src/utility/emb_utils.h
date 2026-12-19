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

#ifndef EMB_UTILS_H
#define EMB_UTILS_H

/*============================ INCLUDES ======================================*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>

#include "emb_compiler.h"
#include "emb_math.h"

#ifndef _WIN64
#   include "RTE_Components.h"
#   include "cmsis_compiler.h"
#endif

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*----------------------------------------------------------------------------*
 * core                                                                       *
 *----------------------------------------------------------------------------*/
/**
 * @brief  get the current time in milliseconds
 */
#if __PERF_COUNTER__
#   define emb_get_ticks   get_system_ms
#else
    extern uint32_t emb_get_ticks(void);
#endif

/*----------------------------------------------------------------------------*
 * Connect                                                                    *
 *----------------------------------------------------------------------------*/
/**
 * @brief  get the number of variadic arguments
 */
#define EMB_VA_NUM_ARGS_IMPL( _0,_1,_2,_3,_4,_5,_6,_7,_8,_9,_10,_11,_12,      \
                             _13,_14,_15,_16,N,...)      N
#define EMB_VA_NUM_ARGS(...)                                                  \
            EMB_VA_NUM_ARGS_IMPL( 0,##__VA_ARGS__,16,15,14,13,12,11,10,9,     \
                                           8,7,6,5,4,3,2,1,0)

/**
 * @brief  concatenate tokens
 */
#define EMB_CONNECT2_IMPL(__A, __B)                        __A##__B
#define EMB_CONNECT3_IMPL(__A, __B, __C)                   __A##__B##__C
#define EMB_CONNECT4_IMPL(__A, __B, __C, __D)              __A##__B##__C##__D
#define EMB_CONNECT5_IMPL(__A, __B, __C, __D, __E)                            \
                                    __A##__B##__C##__D##__E
#define EMB_CONNECT6_IMPL(__A, __B, __C, __D, __E, __F)                       \
                                    __A##__B##__C##__D##__E##__F
#define EMB_CONNECT7_IMPL(__A, __B, __C, __D, __E, __F, __G)                  \
                                    __A##__B##__C##__D##__E##__F##__G
#define EMB_CONNECT8_IMPL(__A, __B, __C, __D, __E, __F, __G, __H)             \
                                    __A##__B##__C##__D##__E##__F##__G##__H
#define EMB_CONNECT9_IMPL(__A, __B, __C, __D, __E, __F, __G, __H, __I)        \
                                    __A##__B##__C##__D##__E##__F##__G##__H##__I

#define ALT_EMB_CONNECT2(__A, __B)        EMB_CONNECT2_IMPL(__A, __B)
#define EMB_CONNECT2(__A, __B)            EMB_CONNECT2_IMPL(__A, __B)
#define EMB_CONNECT3(__A, __B, __C)       EMB_CONNECT3_IMPL(__A, __B, __C)
#define EMB_CONNECT4(__A, __B, __C, __D)                                      \
                EMB_CONNECT4_IMPL(__A, __B, __C, __D)
#define EMB_CONNECT5(__A, __B, __C, __D, __E)                                 \
                EMB_CONNECT5_IMPL(__A, __B, __C, __D, __E)
#define EMB_CONNECT6(__A, __B, __C, __D, __E, __F)                            \
                EMB_CONNECT6_IMPL(__A, __B, __C, __D, __E, __F)
#define EMB_CONNECT7(__A, __B, __C, __D, __E, __F, __G)                       \
                EMB_CONNECT7_IMPL(__A, __B, __C, __D, __E, __F, __G)
#define EMB_CONNECT8(__A, __B, __C, __D, __E, __F, __G, __H)                  \
                EMB_CONNECT8_IMPL(__A, __B, __C, __D, __E, __F, __G, __H)
#define EMB_CONNECT9(__A, __B, __C, __D, __E, __F, __G, __H, __I)             \
                EMB_CONNECT9_IMPL(__A, __B, __C, __D, __E, __F, __G, __H, __I)

#define EMB_CONNECT(...)                                                      \
            ALT_EMB_CONNECT2( EMB_CONNECT,                                    \
                              EMB_VA_NUM_ARGS(__VA_ARGS__))(__VA_ARGS__)

/*----------------------------------------------------------------------------*
 * Misc                                                                       *
 *----------------------------------------------------------------------------*/
#ifdef _WIN64
#   define EMB_ASSERT_NOP() ((void)0)
#else
#   define EMB_ASSERT_NOP() __NOP()
#endif

#ifndef EMB_SAFE_NAME
#   define EMB_SAFE_NAME(__name)     EMB_CONNECT(emb_,__name,__LINE__)
#endif

#ifndef EMB_TIMEOUT_MS
#   define EMB_TIMEOUT_MS(__ms, __CONDITION)                                  \
        do {                                                                  \
            uint32_t EMB_SAFE_NAME(wTimestampStart) = emb_get_ticks();        \
            while (!(__CONDITION)) {                                          \
                uint32_t EMB_SAFE_NAME(wElapsedMs) =                          \
                        emb_get_ticks() - EMB_SAFE_NAME(wTimestampStart);     \
                    if (EMB_SAFE_NAME(wElapsedMs) > (__ms)) {                 \
                        break;                                                \
                    }                                                         \
            }                                                                 \
        } while (0)
#endif

/**
 * @brief  get the container structure from a member pointer
 * @param  ptr:    pointer to the member
 * @param  type:   type of the container structure
 * @param  member: name of the member in the container structure
 */
#ifndef container_of
#   define container_of(ptr, type, member)                               \
    ((type *)((uintptr_t)(ptr) - offsetof(type, member)))
#endif

/**
 * @brief  convert a variable to a specified type (result is an lvalue)
 * @param  __VAR:  the target variable
 * @param  __TYPE: the target type
 */
#ifndef EMB_TYPE_CONVERT
#   define EMB_TYPE_CONVERT(__VAR, __TYPE)          (*((__TYPE *)&(__VAR)))
#endif

/**
 * @brief  safely call a function pointer that has no return value
 * @param  __FUNC_PTR: the target function pointer
 * @param  ...:        optional argument list
 */
#ifndef EMB_INVOKE_RT_VOID
#   define EMB_INVOKE_RT_VOID(__FUNC_PTR, ...)                              \
            do {                                                            \
                if (NULL != (__FUNC_PTR)) (*(__FUNC_PTR))(__VA_ARGS__);     \
                else {                                                      \
                    EMB_LOG_WARNING(                                        \
                        USER,                                               \
                        "function pointer is NULL, cannot invoke"           \
                    );                                                      \
                }                                                           \
            } while (0)
#endif

/**
 * @note do NOT use this macro directly
 */
#define __EMB_USING1(__declare)                                                 \
            for (__declare, *EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr) = NULL;  \
                 EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr)++ == NULL;           \
                )

/**
 * @note do NOT use this macro directly
 */
#define __EMB_USING2(__declare, __on_leave_expr)                                \
            for (__declare, *EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr) = NULL;  \
                 EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr)++ == NULL;           \
                 (__on_leave_expr)                                              \
                )

/**
 * @note do NOT use this macro directly
 */
#define __EMB_USING3(__declare, __on_enter_expr, __on_leave_expr)               \
            for (__declare, *EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr) = NULL;  \
                 EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr)++ == NULL ?          \
                    ((__on_enter_expr),1) : 0;                                  \
                 (__on_leave_expr)                                              \
                )

/**
 * @note do NOT use this macro directly
 */
#define __EMB_USING4(__dcl1, __dcl2, __on_enter_expr, __on_leave_expr)          \
            for (__dcl1,__dcl2,*EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr)= NULL;\
                 EMB_CONNECT3(__EMB_USING_, __LINE__,_ptr)++ == NULL ?          \
                    ((__on_enter_expr),1) : 0;                                  \
                 (__on_leave_expr)                                              \
                )

/**
 * @brief create a code segment with up to two local variables and 
 *        entering/leaving operations
 * @note prototype 1
 *       emb_using(local variable declaration) {
 *           code body 
 *       }
 * 
 * @note prototype 2
 *       emb_using(local variable declaration, {code segment before leaving the body}) {
 *           code body
 *       }
 *
 * @note prototype 3
 *       emb_using( local variable declaration, 
 *                 {code segment before entering the body},
 *                 {code segment before leaving the body}
 *                 ) {
 *           code body 
 *       }
 *
 * @note prototype 4
 *       emb_using( local variable1 declaration,
                    local variable2 with the same type as the local variable 1,
 *                 {code segment before entering the body},
 *                 {code segment before leaving the body}
 *                 ) {
 *           code body 
 *       }
 */
#define emb_using(...)                                                          \
            EMB_CONNECT2(__EMB_USING, EMB_VA_NUM_ARGS(__VA_ARGS__))(__VA_ARGS__)

/**
 * @note do NOT use this macro directly
 */
#define __EMB_WITH2(__type, __addr)                                             \
            emb_using(__type *_=(__addr))

/**
 * @note do NOT use this macro directly
 */
#define __EMB_WITH3(__type, __addr, __item)                                     \
            emb_using(__type *_=(__addr), *__item = _, (void)_, (void)0)
                
/**
 * @brief a with block to access members of a given object
 * 
 * @note prototype 1
 *       emb_with(object type, address of the object) {
 *           you can use _.xxxx to access the members of the object
 *       }
 *
 * @note prototype 2
 *       emb_with(object type, address of the object, name of the iterator) {
 *           you can use your own iterator to access the members of the object
 *       }
 */
#define emb_with(...)                                                           \
            EMB_CONNECT2(__EMB_WITH, EMB_VA_NUM_ARGS(__VA_ARGS__))(__VA_ARGS__)

/*----------------------------------------------------------------------------*
 * ASSERT                                                                     *
 *----------------------------------------------------------------------------*/
/**
 * @brief  assertion macro that halts on failure
 */
#define emb_assert(__COND)                    \
    do{                                       \
        if (!(__COND)) {                      \
            EMB_LOG_ERROR(                    \
                ASSERT,                       \
                "Assertion failed"            \
            );                                \
            while(1) {                        \
                EMB_ASSERT_NOP();             \
            }                                 \
        }                                     \
    }while(0)

/*----------------------------------------------------------------------------*
 * Static Assert                                                              *
 *----------------------------------------------------------------------------*/
/*
 * Unified compile-time assertion macro.
 * Usage: EMB_STATIC_ASSERT(condition, "message");
 * Supports C11 _Static_assert; falls back to typedef trick for older C.
 */
#undef EMB_STATIC_ASSERT
#if EMB_COMPILER_SUPPORT_C11
    /* C11 or later: use _Static_assert */
#   define EMB_STATIC_ASSERT1(__COND)        _Static_assert((__COND), #__COND)
#   define EMB_STATIC_ASSERT2(__COND, __MSG) _Static_assert((__COND), __MSG)
#else
    /* Pre-C11 fallback */
#   define EMB_STATIC_ASSERT1(__COND) \
        typedef char EMB_CONNECT(static_assert_, __LINE__)[(__COND) ? 1 : -1]
#   define EMB_STATIC_ASSERT2(__COND, __MSG) \
        typedef char EMB_CONNECT(static_assert_, __LINE__)[(__COND) ? 1 : -1]
#endif
#define EMB_STATIC_ASSERT(...) \
    EMB_CONNECT(EMB_STATIC_ASSERT, EMB_VA_NUM_ARGS(__VA_ARGS__))(__VA_ARGS__)

/*----------------------------------------------------------------------------*
 * LOG                                                                        *
 *----------------------------------------------------------------------------*/
#if EMB_DEVELOPMENT_MODE
#   define EMB_CFG_ENABLE_LOG                  1
#endif 

/**
 * @brief  bit-mask definitions for log channels
 */
#   define EMB_LOG_CHN_TYPE_INFO         _BV(29)   //!< the channel for generic information
#   define EMB_LOG_CHN_TYPE_WARNING      _BV(30)   //!< the channel for warnings messages
#   define EMB_LOG_CHN_TYPE_ERROR        _BV(31)   //!< the channel for error messages
#   define EMB_LOG_CHN_ASSERT            _BV(31)   //!< the channel dedicated to assert
#   define EMB_LOG_CHN_USER              _BV(0)    //!< the channel for user messages
#   define EMB_LOG_CHN_FIFO              _BV(1)    //!< the channel dedicated to the fifo
#   define EMB_LOG_CHN_LIST              _BV(2)    //!< the channel dedicated to the list
#   define EMB_LOG_CHN_BUTTON            _BV(3)    //!< the channel dedicated to the button service

#   define EMB_LOG_CHN_PFB               _BV(4)    //!< the channel for partial frame buffers
#   define EMB_LOG_CHN_DIRTY_REGION      _BV(5)    //!< the channel for dirty regions

#ifndef EMB_LOG_CHN_TYPE_INFO_ENABLE
#   define EMB_LOG_CHN_TYPE_INFO_ENABLE     1
#endif
#ifndef EMB_LOG_CHN_TYPE_WARNING_ENABLE
#   define EMB_LOG_CHN_TYPE_WARNING_ENABLE  1
#endif
#ifndef EMB_LOG_CHN_TYPE_ERROR_ENABLE
#   define EMB_LOG_CHN_TYPE_ERROR_ENABLE    1
#endif
#ifndef EMB_LOG_CHN_USER_ENABLE
#   define EMB_LOG_CHN_USER_ENABLE          1
#endif
#ifndef EMB_LOG_CHN_FIFO_ENABLE
#   define EMB_LOG_CHN_FIFO_ENABLE          1
#endif
#ifndef EMB_LOG_CHN_LIST_ENABLE
#   define EMB_LOG_CHN_LIST_ENABLE          1
#endif
#ifndef EMB_LOG_CHN_BUTTON_ENABLE
#   define EMB_LOG_CHN_BUTTON_ENABLE        1
#endif
#ifndef EMB_LOG_CHN_PFB_ENABLE
#   define EMB_LOG_CHN_PFB_ENABLE           1
#endif
#ifndef EMB_LOG_CHN_DIRTY_REGION_ENABLE
#   define EMB_LOG_CHN_DIRTY_REGION_ENABLE  1
#endif

/**
 * @brief  the log channel mask for filtering
 */
#define EMB_LOG_CHANNEL_MASK_FILTER      \
    (   (EMB_LOG_CHN_TYPE_INFO_ENABLE    ? EMB_LOG_CHN_TYPE_INFO    : 0) \
      | (EMB_LOG_CHN_TYPE_WARNING_ENABLE ? EMB_LOG_CHN_TYPE_WARNING : 0) \
      | (EMB_LOG_CHN_TYPE_ERROR_ENABLE   ? EMB_LOG_CHN_TYPE_ERROR   : 0) \
      | (EMB_LOG_CHN_USER_ENABLE         ? EMB_LOG_CHN_USER         : 0) \
      | (EMB_LOG_CHN_FIFO_ENABLE         ? EMB_LOG_CHN_FIFO         : 0) \
      | (EMB_LOG_CHN_LIST_ENABLE         ? EMB_LOG_CHN_LIST         : 0) \
      | (EMB_LOG_CHN_BUTTON_ENABLE       ? EMB_LOG_CHN_BUTTON       : 0) \
      | (EMB_LOG_CHN_PFB_ENABLE          ? EMB_LOG_CHN_PFB          : 0) \
      | (EMB_LOG_CHN_DIRTY_REGION_ENABLE ? EMB_LOG_CHN_DIRTY_REGION : 0) )

#if defined(EMB_USE_MID_SEGGER)
#   define EMB_TERMINAL_COLOUR_DEFAULT          "\x1B[0m"
#   define EMB_TERMINAL_COLOUR_GREEN            "\x1B[1;32m"
#   define EMB_TERMINAL_COLOUR_YELLOW           "\x1B[1;33m"
#   define EMB_TERMINAL_COLOUR_RED              "\x1B[1;31m"
#else
#   define EMB_TERMINAL_COLOUR_DEFAULT
#   define EMB_TERMINAL_COLOUR_GREEN
#   define EMB_TERMINAL_COLOUR_RED
#   define EMB_TERMINAL_COLOUR_YELLOW
#endif

/**
 * @brief  the low-level log printf entry
 * @param  wChannelMask:    bit-mask indicating the log channel
 * @param  pchFunctionName: the caller function name
 * @param  pchFormatString: the format string used in printf
 * @param  ...:             optional printf parameters
 */
extern void __emb_log_printf(uint32_t wChannelMask,
                            const char *pchFunctionName,
                            const char *pchFormatString,
                            ...);

#if EMB_CFG_ENABLE_LOG
/**
 * @brief  log entry for generic information
 * @param  __CHN:         channel name (e.g. PIPELINE, OPCODE, HELPER, etc.)
 * @param  __FORMAT_STR:  the format string used in printf
 * @param  ...:           optional printf parameters
 */
#   define EMB_LOG_INFO(__CHN, __FORMAT_STR, ...)                           \
            EMB_LOG_PRINTF_##__CHN(                                         \
                (EMB_LOG_CHN_TYPE_INFO | EMB_LOG_CHN_##__CHN),              \
                __func__,                                                   \
                (__FORMAT_STR),##__VA_ARGS__)

/**
 * @brief  log entry for warning messages
 * @param  __CHN:         channel name (e.g. PIPELINE, OPCODE, HELPER, etc.)
 * @param  __FORMAT_STR:  the format string used in printf
 * @param  ...:           optional printf parameters
 */
#   define EMB_LOG_WARNING(__CHN, __FORMAT_STR, ...)                        \
            EMB_LOG_PRINTF_##__CHN(                                         \
                (EMB_LOG_CHN_TYPE_WARNING | EMB_LOG_CHN_##__CHN),           \
                __func__,                                                   \
                (__FORMAT_STR),##__VA_ARGS__)

/**
 * @brief  log entry for error messages
 * @param  __CHN:         channel name (e.g. PIPELINE, OPCODE, HELPER, etc.)
 * @param  __FORMAT_STR:  the format string used in printf
 * @param  ...:           optional printf parameters
 */
#   define EMB_LOG_ERROR(__CHN, __FORMAT_STR, ...)                          \
            EMB_LOG_PRINTF_##__CHN(                                         \
                (EMB_LOG_CHN_TYPE_ERROR | EMB_LOG_CHN_##__CHN),             \
                __func__,                                                   \
                (__FORMAT_STR),##__VA_ARGS__)

#else
#   define EMB_LOG_INFO(__CHN, __FORMAT_STR, ...)      do{} while(0)
#   define EMB_LOG_WARNING(__CHN, __FORMAT_STR, ...)   do{} while(0)
#   define EMB_LOG_ERROR(__CHN, __FORMAT_STR, ...)     do{} while(0)
#endif

/**
 * @brief  log printf entry dedicated to user messages
 */
#ifndef EMB_LOG_PRINTF_USER
#   define EMB_LOG_PRINTF_USER        __emb_log_printf
#endif

/**
 * @brief  log printf entry dedicated to FIFO service
 */
#ifndef EMB_LOG_PRINTF_FIFO
#   define EMB_LOG_PRINTF_FIFO        __emb_log_printf
#endif

/**
 * @brief  log printf entry dedicated to List service
 */
#ifndef EMB_LOG_PRINTF_LIST
#   define EMB_LOG_PRINTF_LIST        __emb_log_printf
#endif

/**
 * @brief  log printf entry dedicated to the button service
 */
#ifndef EMB_LOG_PRINTF_BUTTON
#   define EMB_LOG_PRINTF_BUTTON      __emb_log_printf
#endif

#ifndef EMB_LOG_PRINTF_ASSERT
#   define EMB_LOG_PRINTF_ASSERT      __emb_log_printf
#endif

#ifndef EMB_LOG_PRINTF_PFB
#   define EMB_LOG_PRINTF_PFB         __emb_log_printf
#endif

#ifndef EMB_LOG_PRINTF_DIRTY_REGION
#   define EMB_LOG_PRINTF_DIRTY_REGION __emb_log_printf
#endif

/*----------------------------------------------------------------------------*
 * PRINTF                                                                     *
 *----------------------------------------------------------------------------*/

/**
 * @brief  redirect printf to the nanoprintf library
 */
#if defined(EMB_USE_MID_NANOPRINTF)
#   define snprintf  npf_snprintf
#   define vprintf   npf_vpprintf
#   define vsnprintf npf_vsnprintf
#endif

#if EMB_CFG_ENABLE_LOG
/**
 * @brief  the low-level printf entry (redefine for retargeting)
 */
#ifndef EMB_PORT_PRINTF
#   if defined(EMB_USE_MID_SEGGER)
#   define EMB_PORT_PRINTF(__format, ...)          SEGGER_RTT_printf(0, (__format), ##__VA_ARGS__)
#   undef PERF_COUNTER_PRINTF
#   define PERF_COUNTER_PRINTF(__format, ...)      SEGGER_RTT_printf(0, (__format), ##__VA_ARGS__)
#   else
#   define EMB_PORT_PRINTF(__format, ...)          printf(__format, ##__VA_ARGS__)
#   endif
#endif

#else 
#   define EMB_PORT_PRINTF(__format, ...)           do{} while(0)
#   undef PERF_COUNTER_PRINTF
#   define PERF_COUNTER_PRINTF(__format, ...)       do{} while(0)
#endif

/**
 * @brief  maximum string length for log formatting (default 256)
 * @note   ensure sufficient stack memory is available
 */
#ifndef EMB_LOG_MAX_STRING_LEN
#   define EMB_LOG_MAX_STRING_LEN        256
#endif

/*----------------------------------------------------------------------------*
 * Atomic Operation                                                           *
 *----------------------------------------------------------------------------*/
#if EMB_ENABLE_ATOMIC_ACCESS
#   include <stdatomic.h>
#   define emb_load(var, type)        atomic_load_explicit(&(var), (type))
#   define emb_store(var, val, type)  atomic_store_explicit(&(var), (val), (type))
#else 
#   define emb_load(var, type)        (var)
#   define emb_store(var, val, type)  (var = val)
#endif

/*----------------------------------------------------------------------------*
 * PT Operations                                                              *
 *----------------------------------------------------------------------------*/
/*
Protothreads open source BSD-style license
The protothreads library is released under an open source license that allows 
both commercial and non-commercial use without restrictions. The only 
requirement is that credits is given in the source code and in the documentation 
for your product.

The full license text follows.

Copyright (c) 2004-2005, Swedish Institute of Computer Science.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
1. Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.
3. Neither the name of the Institute nor the names of its contributors
may be used to endorse or promote products derived from this software
without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS `AS IS' AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
SUCH DAMAGE.

Author: Adam Dunkels
*/
#define EMB_PT_BEGIN(__state)                                                  \
            enum {                                                             \
                count_offset = __COUNTER__ + 1,                                \
            };                                                                 \
            uint8_t *pchPTState = &(__state);                                  \
            switch (__state) {                                                 \
                case __COUNTER__ - count_offset: 

#define EMB_PT_ENTRY(...)                                                      \
                    (*pchPTState) = (__COUNTER__ - count_offset + 1) >> 1;     \
                    __VA_ARGS__                                                \
                case (__COUNTER__ - count_offset) >> 1: (void)(*pchPTState);
            
#define EMB_PT_YIELD(...)                                                      \
            EMB_PT_ENTRY(return __VA_ARGS__;)
            
#define EMB_PT_END()                                                           \
                    (*pchPTState) = 0;                                         \
                    break;                                                     \
            }

#define EMB_PT_GOTO_PREV_ENTRY(...)    return __VA_ARGS__;

#define EMB_PT_WAIT_UNTIL(__CONDITION, ...)                                    \
            {                                                                  \
            EMB_PT_ENTRY()                                                     \
                __VA_ARGS__;                                                   \
                if (!(__CONDITION)) {                                          \
                    EMB_PT_GOTO_PREV_ENTRY(FSM_ON_GOING);                      \
                }                                                              \
            }

#define EMB_PT_WAIT_FOR_OBJ_UNTIL(__CONDITION, ...)                            \
            {                                                                  \
            EMB_PT_ENTRY()                                                     \
                __VA_ARGS__;                                                   \
                if (!(__CONDITION)) {                                          \
                    EMB_PT_GOTO_PREV_ENTRY(FSM_WAIT_FOR_IPC);                  \
                }                                                              \
            }

#define EMB_PT_WAIT_FOR_RES_UNTIL(__CONDITION, ...)                            \
            {                                                                  \
            EMB_PT_ENTRY()                                                     \
                __VA_ARGS__;                                                   \
                if (!(__CONDITION)) {                                          \
                    EMB_PT_GOTO_PREV_ENTRY(FSM_WAIT_FOR_RESOURCE);             \
                }                                                              \
            }

#define EMB_PT_DELAY_MS(__ms, ...)                                             \
            {                                                                  \
                EMB_PT_ENTRY(                                                  \
                    static uint32_t EMB_SAFE_NAME(s_wTimestamp);               \
                    EMB_UNUSED(EMB_SAFE_NAME(s_wTimestamp));                   \
                    uint32_t *EMB_SAFE_NAME(pwTimestamp)                       \
                        = (&EMB_SAFE_NAME(s_wTimestamp), ##__VA_ARGS__);       \
                    *EMB_SAFE_NAME(pwTimestamp) = emb_get_ticks();             \
                )                                                              \
                EMB_SAFE_NAME(pwTimestamp)                                     \
                    = (&EMB_SAFE_NAME(s_wTimestamp), ##__VA_ARGS__);           \
                uint32_t EMB_SAFE_NAME(wElapsedMs) =                           \
                    emb_get_ticks() - *EMB_SAFE_NAME(pwTimestamp);             \
                if (EMB_SAFE_NAME(wElapsedMs) < (__ms)) {                      \
                    EMB_PT_GOTO_PREV_ENTRY(FSM_ON_GOING);                      \
                }                                                              \
            }


#define EMB_PT_REPORT_STATUS(...)                                              \
            EMB_PT_ENTRY(                                                      \
                return __VA_ARGS__;                                            \
            )
            
#define EMB_PT_RETURN(...)                                                     \
        {                                                                      \
            (*pchPTState) = 0;                                                 \
            return __VA_ARGS__;                                                \
        }

/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_UTILS_H */
