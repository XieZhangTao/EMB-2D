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
#include "./emb_2d_conf.h"
#include "emb_utils.h"
#include <stdarg.h>

#if defined(__clang__)
#   pragma clang diagnostic ignored "-Wformat-nonliteral"
#   pragma clang diagnostic ignored "-Wreserved-identifier"
#   pragma clang diagnostic ignored "-Wconditional-uninitialized"
#   pragma clang diagnostic ignored "-Wcast-align"
#   pragma clang diagnostic ignored "-Wmissing-prototypes"
#endif

/*============================ IMPLEMENTATION ================================*/

/*******************************************************************************
* @brief Log output function
* @param wChannelMask: the channel mask of the log
* @param pchFunctionName: the function name
* @param pchFormatString: the format string used in printf
* @param ...: the optional parameters
*******************************************************************************/
EMB_WEAK
void __emb_log_printf(uint32_t wChannelMask,
                     const char *pchFunctionName,
                     const char *pchFormatString,
                     ...)
{
    if ((EMB_LOG_CHANNEL_MASK_FILTER & wChannelMask) != wChannelMask) {
        return;
    }

    int iStringRealSize;
    char pchStringBuffer[EMB_LOG_MAX_STRING_LEN];
    va_list ap;
    va_start(ap, pchFormatString);
    iStringRealSize = vsnprintf(pchStringBuffer, EMB_LOG_MAX_STRING_LEN,
                                pchFormatString, ap);
    va_end(ap);
    iStringRealSize = MIN(EMB_LOG_MAX_STRING_LEN - 1, iStringRealSize);
    pchStringBuffer[iStringRealSize] = '\0';

    if        (wChannelMask & EMB_LOG_CHN_TYPE_ERROR)  {
        EMB_PORT_PRINTF(EMB_TERMINAL_COLOUR_RED
                           "[ERROR][%s]%s\r\n"
                           EMB_TERMINAL_COLOUR_DEFAULT,
                           pchFunctionName,
                           pchStringBuffer);
    } else if (wChannelMask & EMB_LOG_CHN_TYPE_WARNING){
        EMB_PORT_PRINTF(EMB_TERMINAL_COLOUR_YELLOW
                           "[WARNING][%s]%s\r\n"
                           EMB_TERMINAL_COLOUR_DEFAULT,
                           pchFunctionName,
                           pchStringBuffer);
    } else if (wChannelMask & EMB_LOG_CHN_TYPE_INFO)   {
        EMB_PORT_PRINTF(EMB_TERMINAL_COLOUR_GREEN
                           "[INFO][%s]%s\r\n"
                           EMB_TERMINAL_COLOUR_DEFAULT,
                           pchFunctionName,
                           pchStringBuffer);
    }
}
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*=============================== END ========================================*/
