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
 * @brief  start or resume one frame until it completes or must wait
 * @param  ptDisplay: display to advance
 * @retval FSM_OK the frame is fully transferred or there was nothing to draw
 * @retval FSM_ON_GOING waiting for frame sync or a pixel transfer to finish
 * @retval FSM_WAIT_FOR_RESOURCE waiting for a free PFB block
 * @note   Modify this display's widget tree only before the first call or
 *         after FSM_OK and before the next call. This includes creating,
 *         editing, deleting or reparenting widgets and rebinding the root.
 *         On either wait result, call again with the same display. The
 *         scheduler may retain widget pointers across calls until FSM_OK.
 */
extern
emb_2d_fsm_t emb_2d_scheduler_step(emb_2d_display_t *ptDisplay);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_SCHEDULER_H */
