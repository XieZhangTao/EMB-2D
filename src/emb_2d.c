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

/*============================ INCLUDES ======================================*/
#include "emb_2d.h"
#include "./widget/emb_2d_widget_private.h"

/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/**
 * @brief  Initialize the 2D engine
 */
void emb_2d_init(void)
{
    emb_2d_widget_pool_init();

#if EMB_2D_WIDGET_ENABLE_CONTAINER
    emb_2d_widget_register_container();
#endif

#if EMB_2D_WIDGET_ENABLE_BUTTON
    emb_2d_widget_register_button();
#endif

#if EMB_2D_WIDGET_ENABLE_BAR
    emb_2d_widget_register_bar();
#endif

#if EMB_2D_WIDGET_ENABLE_LABEL
    emb_2d_widget_register_label();
#endif

#if EMB_2D_WIDGET_ENABLE_IMAGE
    emb_2d_widget_register_image();
#endif
}
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
