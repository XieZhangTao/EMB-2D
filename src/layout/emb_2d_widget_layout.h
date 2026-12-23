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

#ifndef EMB_2D_WIDGET_LAYOUT_H
#define EMB_2D_WIDGET_LAYOUT_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_class.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/* Layout updates geometry only. The widget layer invalidates old and new paint bounds. */
/**
 * @brief  resolve and apply a widget's requested layout
 * @param  ptWidget:  widget being laid out
 * @param  tPosition: requested fixed position
 * @param  tSize:     requested size, with zero selecting automatic size
 * @param  tAlign:    alignment inside the parent
 * @param  iOffsetX:  horizontal alignment offset
 * @param  iOffsetY:  vertical alignment offset
 * @return true when geometry or sizing mode changed
 */
extern
bool emb_2d_widget_layout_apply(emb_2d_widget_t   *ptWidget,
                                emb_2d_location_t  tPosition,
                                emb_2d_size_t      tSize,
                                emb_2d_align_t     tAlign,
                                emb_2d_value_t     iOffsetX,
                                emb_2d_value_t     iOffsetY);

/**
 * @brief  set alignment and position the widget using its current size
 * @param  ptWidget: widget to align
 * @param  tAlign:   alignment inside the parent or screen
 * @param  iOffsetX: horizontal alignment offset
 * @param  iOffsetY: vertical alignment offset
 * @return true when the resolved region changed
 * @note   A fixed widget enters aligned mode even if the stored values match.
 */
extern
bool emb_2d_widget_layout_set_alignment(emb_2d_widget_t *ptWidget,
                                        emb_2d_align_t   tAlign,
                                        emb_2d_value_t   iOffsetX,
                                        emb_2d_value_t   iOffsetY);

/**
 * @brief  reapply stored alignment after the parent or screen changes
 * @param  ptWidget: widget whose current size and alignment are reused
 * @return true when the resolved region changed
 * @note   Fixed widgets and detached roots keep their current position.
 */
extern
bool emb_2d_widget_layout_realign(emb_2d_widget_t *ptWidget);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_LAYOUT_H */
