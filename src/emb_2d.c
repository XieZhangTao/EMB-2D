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
    emb_2d_widget_t_pool_init();

#if EMB_2D_DEBUG_SHOW_WIDGET_POOL
    emb_2d_widget_pool_reset_usage();
#endif

#if EMB_2D_WIDGET_ENABLE_CONTAINER
    emb_2d_widget_container_init();
#endif

#if EMB_2D_WIDGET_ENABLE_BAR
    emb_2d_widget_bar_init();
#endif

#if EMB_2D_WIDGET_ENABLE_LABEL
    emb_2d_widget_label_init();
#endif

#if EMB_2D_WIDGET_ENABLE_IMAGE
    emb_2d_widget_image_init();
#endif
}
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
