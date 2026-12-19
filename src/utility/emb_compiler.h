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

#ifndef EMB_COMPILER_H
#define EMB_COMPILER_H

/*============================ INCLUDES ======================================*/

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/**
 * @brief Determine the compiler type
 */
#if defined(__IAR_SYSTEMS_ICC__)
#   undef IS_COMPILER_IAR
#   define IS_COMPILER_IAR                  1
#elif defined(__TI_ARM__)
#   undef IS_COMPILER_TI_ARM
#   define IS_COMPILER_TI_ARM               1
#elif defined(__TASKING__)
#   undef IS_COMPLER_TASKING
#   define IS_COMPLER_TASKING               1
#elif defined ( __CSMC__ )
#   undef IS_COMPILER_COSMIC
#   define IS_COMPILER_COSMIC               1
#elif ((__ARMCC_VERSION >= 5000000) && (__ARMCC_VERSION < 6000000))
#   undef IS_COMPILER_ARM_COMPILER_5
#   define IS_COMPILER_ARM_COMPILER_5       1
#elif defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
#   undef IS_COMPILER_ARM_COMPILER_6
#   define IS_COMPILER_ARM_COMPILER_6       1
#elif defined(__ti__)
#undef IS_COMPILER_TI_ARM_CLANG
#   define IS_COMPILER_TI_ARM_CLANG         1
#else
#   if defined(__clang__) &&                                                   \
    !IS_COMPILER_ARM_COMPILER_6 &&                                         \
    !IS_COMPILER_TI_ARM_CLANG
#       undef  IS_COMPILER_LLVM
#       define IS_COMPILER_LLVM                 1
#   elif defined(__GNUC__) && !(  defined(IS_COMPILER_ARM_COMPILER)        \
                            ||  defined(IS_COMPILER_LLVM)                  \
                            ||  defined(IS_COMPILER_IAR))
#       undef IS_COMPILER_GCC
#       define IS_COMPILER_GCC              1
#   endif
#endif
#undef IS_COMPILER_ARM_COMPILER
#if defined(IS_COMPILER_ARM_COMPILER_5) && IS_COMPILER_ARM_COMPILER_5  \
||  defined(IS_COMPILER_ARM_COMPILER_6) && IS_COMPILER_ARM_COMPILER_6
#   define IS_COMPILER_ARM_COMPILER         1
#endif

/**
 * @brief Determine the compiler's support for the C99 standard
 */
#undef IS_COMPILER_SUPPORT_C99
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#   define IS_COMPILER_SUPPORT_C99          1
#endif

/**
 * @brief Determine the compiler's support for the C11 standard
 */
#undef IS_COMPILER_SUPPORT_C11
#if defined(__STDC_VERSION__) && __STDC_VERSION__ > 199901L
#   define IS_COMPILER_SUPPORT_C11          1
#endif

/**
 * @brief an attribute for static variables that no initialisation is required 
 *        in the C startup process.
 */
#ifndef EMB_NOINIT
#   if     defined(IS_COMPILER_ARM_COMPILER_5)
#       define EMB_NOINIT   __attribute__(( section( ".bss.noinit"),zero_init))
#   elif   defined(IS_COMPILER_ARM_COMPILER_6)
#       define EMB_NOINIT   __attribute__(( section( ".bss.noinit")))
#   elif   defined(IS_COMPILER_IAR)
#       define EMB_NOINIT   __no_init
#   elif   (defined(IS_COMPILER_GCC) || defined(IS_COMPILER_LLVM)) && !defined(__APPLE__)
#       define EMB_NOINIT   __attribute__(( section( ".bss.noinit")))
#   else
#       define EMB_NOINIT
#   endif
#endif

/**
 * @brief a wrapper for __attribute__((nonnull))
 */
#ifndef EMB_NONULL
#   if  defined(IS_COMPILER_ARM_COMPILER_5) ||\
        defined(IS_COMPILER_ARM_COMPILER_6) ||\
        defined(IS_COMPILER_GCC)            ||\
        defined(IS_COMPILER_LLVM)
#       define EMB_NONULL(...)     __attribute__((nonnull(__VA_ARGS__)))
#   else
#       define EMB_NONULL(...)
#   endif
#endif

/**
 * @brief a macro to mark weak function or symbol
 */
#ifndef EMB_WEAK
#   if     defined(IS_COMPILER_ARM_COMPILER_5) || defined(IS_COMPILER_IAR)
#       define EMB_WEAK            __weak
#   elif   defined(IS_COMPILER_ARM_COMPILER_6) ||\
       defined(IS_COMPILER_GCC)                ||\
       defined(IS_COMPILER_LLVM)
#       define EMB_WEAK            __attribute__((weak))
#   else
#       define EMB_WEAK
#   endif
#endif

/** 
 * @brief a macro to mark unused variables and let the compiler happy
 */
#ifndef EMB_UNUSED
#   define EMB_UNUSED(__VAR)     (void)(__VAR)
#endif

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
#endif /* EMB_COMPILER_H */
