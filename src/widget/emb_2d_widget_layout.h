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
/**
 * @brief  show or hide a widget and its whole subtree
 * @param  ptWidget:   widget to show or hide
 * @param  bIsVisible: true to draw the widget, false to skip it and its
 *                     children entirely
 * @note   Toggling marks the widget's area dirty so the next pass repaints
 *         either the widget or what lies underneath it.
 */
extern
void emb_2d_widget_set_visible(emb_2d_widget_t *ptWidget,
                               bool             bIsVisible);

/**
 * @brief  resize a widget
 * @param  ptWidget: widget to resize
 * @param  iWidth:   new width in pixels
 * @param  iHeight:  new height in pixels
 * @note   Zero selects the measured text size for labels and the source size
 *         for image widgets on that axis.
 */
extern
void emb_2d_widget_set_size(emb_2d_widget_t *ptWidget,
                            emb_2d_value_t   iWidth,
                            emb_2d_value_t   iHeight);

/**
 * @brief  place a widget at a fixed position in global (screen) coordinates
 * @param  ptWidget: widget to position
 * @param  iX:       x coordinate in global (screen) coordinates
 * @param  iY:       y coordinate in global (screen) coordinates
 */
extern
void emb_2d_widget_set_position(emb_2d_widget_t *ptWidget,
                                emb_2d_value_t   iX,
                                emb_2d_value_t   iY);

/**
 * @brief  align a widget inside its parent, shifted by an offset
 * @param  ptWidget:  widget to align
 * @param  tAlign:    alignment inside the parent (emb_2d_align_t)
 * @param  iOffsetX:  x shift applied after the alignment
 * @param  iOffsetY:  y shift applied after the alignment
 */
extern
void emb_2d_widget_align(emb_2d_widget_t *ptWidget,
                         emb_2d_align_t   tAlign,
                         emb_2d_value_t   iOffsetX,
                         emb_2d_value_t   iOffsetY);

/**
 * @brief  apply position, size and alignment in a single pass
 * @param  ptWidget:  widget to place
 * @param  tPosition: fixed position in global (screen) coordinates
 * @param  tSize:     new width and height (zero selects auto size for Label and Image)
 * @param  tAlign:    alignment inside the parent
 * @param  iOffsetX:  x shift applied after the alignment
 * @param  iOffsetY:  y shift applied after the alignment
 * @return true when the resolved region changed, in which case it has already
 *         been marked dirty; false when nothing moved or resized
 * @note   Callers can pass a full snapshot of the desired state: values equal
 *         to the widget's current state are ignored. A widget that is already
 *         aligned stays aligned when only its size changes; a changed position
 *         switches it back to a fixed position, and a changed alignment wins
 *         over a changed position.
 * @note   Unlike calling emb_2d_widget_set_size()/set_position()/align() in
 *         turn, the old and the new rectangle are marked dirty once each, so a
 *         create block does not fill the dirty-region pool.
 */
extern
bool emb_2d_widget_apply_layout(emb_2d_widget_t   *ptWidget,
                                emb_2d_location_t  tPosition,
                                emb_2d_size_t      tSize,
                                emb_2d_align_t     tAlign,
                                emb_2d_value_t     iOffsetX,
                                emb_2d_value_t     iOffsetY);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_LAYOUT_H */
