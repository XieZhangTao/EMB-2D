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

#ifndef EMB_2D_STYLE_H
#define EMB_2D_STYLE_H

/*============================ INCLUDES ======================================*/
#include "./core/emb_2d_color.h"

#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct{
    emb_2d_color_t tColor;
    uint8_t chOpacity;
    uint8_t chRadius;
} emb_2d_style_background_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chOpacity;
    uint8_t chWidth;
} emb_2d_style_border_dsc_t;

typedef struct{
    emb_2d_color_t tBackgroundColor;
    emb_2d_color_t tBorderColor;
    emb_2d_color_t tOutlineColor;
    uint8_t chBorderWidth;
    uint8_t chOutlineWidth;
    uint8_t chOutlinePadding;
} emb_2d_style_focus_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chOpacity;
    uint8_t chWidth;
    uint8_t chPadding;
} emb_2d_style_outline_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chOpacity;
    uint8_t chBlur;
    uint8_t chSpread;
    int8_t  chOffsetX;
    int8_t  chOffsetY;
} emb_2d_style_shadow_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
} emb_2d_style_indicator_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chOpacity;
    uint8_t chWidth;
    uint8_t chHeight;
    uint8_t chRadius;
} emb_2d_style_knob_dsc_t;

typedef struct{
    emb_2d_color_t tBackgroundColor;
    emb_2d_color_t tIndicatorColor;
    uint8_t chOpacity;
    uint8_t chRadius;
    uint8_t chAlign;
} emb_2d_style_scrollbar_dsc_t;

typedef struct{
    emb_2d_color_t tFillColor;
    emb_2d_color_t tTextColor;
} emb_2d_style_selector_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chLineType;
    uint8_t chOpacity;
    uint16_t hwBlinkInterval;
} emb_2d_style_cursor_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chOpacity;
    uint8_t chLineSpace;
    uint8_t chLetterSpace;
    uint8_t chAlign;
} emb_2d_style_text_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t        chOpacity;
    uint8_t        chAlign;
} emb_2d_style_image_dsc_t;

typedef struct{
    emb_2d_color_t tColor;
    uint8_t chWidth;
    uint8_t chOpacity;
    uint8_t chRadius;
    uint8_t chDashWidth;
    uint8_t chDashGap;
} emb_2d_style_line_dsc_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_STYLE_H */
