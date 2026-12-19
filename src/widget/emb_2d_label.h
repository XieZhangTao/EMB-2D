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

#ifndef EMB_2D_LABEL_H
#define EMB_2D_LABEL_H

/*============================ INCLUDES ======================================*/
#include "./widget/emb_2d_widget_class.h"
#include "./core/emb_2d_style.h"
#include "./font/emb_2d_font.h"

#if EMB_2D_WIDGET_ENABLE_LABEL
#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
/*============================ TYPES =========================================*/
typedef struct {
    emb_2d_widget_class_t         tWidgetClass;   /*!< base class, first member for casts     */
    const emb_2d_font_t          *ptFont;         /*!< borrowed font                          */
    const char                   *pchText;        /*!< borrowed NUL-terminated UTF-8 string   */
    emb_2d_style_background_dsc_t tBackground;    /*!< background style descriptor            */
    emb_2d_style_text_dsc_t       tText;          /*!< text style descriptor                  */
    emb_2d_size_t                 tRequestedSize; /*!< zero selects auto sizing on that axis  */
    emb_2d_size_t                 tTextSize;      /*!< bounds on auto axes, logical size on fixed axes */
    int8_t                        chTextLeft;     /*!< left overhang, relative to text origin  */
    int8_t                        chTextTop;      /*!< top overhang, relative to text origin   */
    int16_t                       iGlyphTop;      /*!< minimum glyph top relative to baseline */
    int16_t                       iGlyphBottom;   /*!< maximum glyph bottom, exclusive        */
} emb_2d_label_t;

/**
 * @brief  Editable label layout, background and text.
 */
typedef struct {
    struct {
        emb_2d_value_t     x;
        emb_2d_value_t     y;
    } pos;                                  /*!< fixed position in screen coordinates (px)        */

    struct {
        emb_2d_value_t     width;
        emb_2d_value_t     height;
    } size;                                 /*!< zero uses the text size on that axis             */

    emb_2d_align_t         align;           /*!< widget alignment inside the parent               */
    emb_2d_value_t         offsetx;         /*!< horizontal offset after alignment (px)           */
    emb_2d_value_t         offsety;         /*!< vertical offset after alignment (px)             */
    bool                   visible;         /*!< false hides the widget and its children          */

    struct {
        emb_2d_color_t     color;           /*!< background fill color                            */
        uint8_t            opacity;         /*!< 0 = transparent, 255 = opaque                    */
        uint8_t            radius;          /*!< corner radius (px)                               */
    } background;

    emb_2d_color_t         color;           /*!< text color                                       */
    uint8_t                opacity;         /*!< text opacity (0 to 255)                          */
    uint8_t                lineSpace;       /*!< extra spacing between lines (px)                 */
    uint8_t                letterSpace;     /*!< extra spacing between characters (px)            */
    uint8_t                textAlign;       /*!< text alignment inside the label                  */

    const emb_2d_font_t   *font;            /*!< borrowed font                                    */
    const char            *text;            /*!< borrowed NUL-terminated UTF-8 string             */
} emb_2d_label_style_edit_t;

/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/**
 * @brief  register the label widget type and its vtable
 */
extern
void emb_2d_widget_label_init(void);

/**
 * @brief  create an empty label with a transparent background
 * @param  ptParent: parent widget, or NULL to create a detached label
 * @return new widget slot, or NULL when the pool is exhausted
 * @note   The font defaults to EMB_2D_FONT_DEFAULT.
 *         Set the text and optional custom font through emb_2d_widget_edit(). Each dimension
 *         defaults to the measured text size. A positive size fixes that axis.
 *         The font and string must remain valid and unchanged while in use.
 */
extern
emb_2d_widget_t *emb_2d_label_create(emb_2d_widget_t *ptParent);

/**
 * @brief  refresh cached text metrics for the requested layout size
 * @note   Used by the widget layout code when an axis switches sizing mode.
 */
extern
void emb_2d_label_update_metrics(emb_2d_label_t *ptLabel, emb_2d_size_t tRequestedSize);

/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_ENABLE_LABEL */
#endif /* EMB_2D_LABEL_H */
