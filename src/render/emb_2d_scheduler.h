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

#ifndef EMB_2D_SCHEDULER_H
#define EMB_2D_SCHEDULER_H

/*============================ INCLUDES ======================================*/
#include "./render/emb_2d_display.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  run one step of the display scheduler (protothread)
 * @param  ptDisplay: pointer to the display
 * @return FSM_OK when the whole frame has been flushed, or at once when there
 *         is nothing to flush,
 *         FSM_ON_GOING while waiting for the display hardware,
 *         FSM_WAIT_FOR_RESOURCE while no PFB block is available
 */
extern
emb_2d_fsm_t emb_2d_scheduler_handle(emb_2d_display_t *ptDisplay);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_SCHEDULER_H */
