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

#ifndef EMB_2D_BUTTON_H
#define EMB_2D_BUTTON_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_class.h"
#include "./core/emb_2d_style.h"

#if EMB_2D_WIDGET_ENABLE_BUTTON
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
    emb_2d_style_border_dsc_t     tBorder;      /*!< border style descriptor             */
    emb_2d_style_focus_dsc_t      tFocus;       /*!< focus style descriptor              */
} emb_2d_button_t;

/**
 * @brief  Editable button layout, background, border and focus styles.
 * @note   The focused fill shares the background opacity and corner radius.
 *         Focus borders and outlines are opaque. Zero width hides either ring.
 */
typedef struct {
    struct {
        emb_2d_value_t     x;
        emb_2d_value_t     y;
    } pos;                                  /*!< fixed position in screen coordinates (px)        */

    struct {
        emb_2d_value_t     width;
        emb_2d_value_t     height;
    } size;                                 /*!< widget dimensions in pixels                      */

    emb_2d_align_t         align;           /*!< widget alignment inside the parent               */
    emb_2d_value_t         offsetx;         /*!< horizontal offset after alignment (px)           */
    emb_2d_value_t         offsety;         /*!< vertical offset after alignment (px)             */
    bool                   visible;         /*!< false hides the widget and its children          */

    struct {
        emb_2d_color_t     color;           /*!< background fill color                            */
        uint8_t            opacity;         /*!< 0 = transparent, 255 = opaque                    */
        uint8_t            radius;          /*!< corner radius (px)                               */
    } background;

    struct {
        emb_2d_color_t     color;           /*!< border color                                     */
        uint8_t            opacity;         /*!< 0 = transparent, 255 = opaque                    */
        uint8_t            width;           /*!< border thickness (px), zero hides the border     */
    } border;

    struct {
        emb_2d_color_t     background_color;
        emb_2d_color_t     border_color;
        emb_2d_color_t     outline_color;
        uint8_t            border_width;
        uint8_t            outline_width;
        uint8_t            outline_padding; /*!< gap between the button and its outline (px)     */
    } focus;

    bool                   focused;         /*!< use the focus style when true                   */
} emb_2d_button_style_edit_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  register the button widget type and its vtable
 */
extern
void emb_2d_widget_register_button(void);

/**
 * @brief  allocate and initialize a button widget
 * @param  ptParent: parent widget, or NULL for a detached root widget
 * @return pointer to the new widget's @ref emb_2d_widget_t slot, or NULL when
 *         the widget pool is exhausted
 */
extern
emb_2d_widget_t *emb_2d_button_create(emb_2d_widget_t *ptParent);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_ENABLE_BUTTON */
#endif /* EMB_2D_BUTTON_H */
