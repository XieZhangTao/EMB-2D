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

#ifndef EMB_2D_BAR_H
#define EMB_2D_BAR_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_class.h"
#include "./core/emb_2d_style.h"

#if EMB_2D_WIDGET_ENABLE_BAR
#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_widget_class_t         tWidgetClass; /*!< base class, must be first; casts to
                                                     emb_2d_widget_class_t* are valid    */
    emb_2d_style_background_dsc_t tBackground;  /*!< background style descriptor         */
    emb_2d_style_indicator_dsc_t  tIndicator;   /*!< indicator style descriptor          */
    emb_2d_value_t                iValue;       /*!< current value of the bar            */
    emb_2d_value_t                iMinValue;    /*!< minimum value of the bar            */
    emb_2d_value_t                iMaxValue;    /*!< maximum value of the bar            */
} emb_2d_bar_t;

typedef struct {
    emb_2d_location_t              pos;
    emb_2d_size_t                  size;
    emb_2d_align_t                 align;
    emb_2d_value_t                 offsetx;
    emb_2d_value_t                 offsety;
    bool                           visible;
    emb_2d_style_background_dsc_t  background;
    emb_2d_style_indicator_dsc_t   indicator; /*!< fill color; uses the track's opacity and radius */
    emb_2d_value_t                 value;     /*!< drawn within the range; an empty range draws only the track */
    emb_2d_value_t                 min_value;
    emb_2d_value_t                 max_value;
} emb_2d_bar_style_edit_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  register the bar widget type and its vtable
 */
extern
void emb_2d_widget_bar_init(void);

/**
 * @brief  create a horizontal bar with a default range of 0 to 100 and value 0
 * @param  ptParent: parent widget, or NULL to create a detached bar
 * @return new widget slot, or NULL when the pool is exhausted
 */
extern
emb_2d_widget_t *emb_2d_bar_create(emb_2d_widget_t *ptParent);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_ENABLE_BAR */
#endif /* EMB_2D_BAR_H */
