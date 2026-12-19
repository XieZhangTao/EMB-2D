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

#ifndef EMB_2D_WIDGET_SUGAR_H
#define EMB_2D_WIDGET_SUGAR_H

/*============================ INCLUDES ======================================*/
#ifdef   __cplusplus
extern "C" {
#endif
/*============================ MACROS ========================================*/
/*============================ MACROFIED FUNCTIONS ===========================*/
#define EMB_2D_WIDGET_CREATE2(__type, __parent)                                                   \
            emb_2d_widget_t *EMB_SAFE_NAME(widget)                                                \
                            = EMB_CONNECT(emb_2d_, __type, _create)(__parent);                    \
            EMB_CONNECT3(emb_2d_, __type, _style_edit_t)                                          \
                EMB_SAFE_NAME(tEdit) = {0};                                                       \
            emb_using(const emb_2d_widget_vtable_t *ptTable =                                     \
                      emb_2d_widget_get_vtable(EMB_SAFE_NAME(widget)->tWidgetClass.u8WidgetType), \
                      ptTable->pfnStyleEditBegin(EMB_SAFE_NAME(widget), &EMB_SAFE_NAME(tEdit)),   \
                      ptTable->pfnStyleEditCommit(EMB_SAFE_NAME(widget), &EMB_SAFE_NAME(tEdit)))  \
                emb_with(EMB_CONNECT3(emb_2d_, __type, _style_edit_t), &EMB_SAFE_NAME(tEdit))

#define EMB_2D_WIDGET_CREATE3(__type, __parent, __widget)                                         \
            (__widget) = EMB_CONNECT(emb_2d_, __type, _create)(__parent);                         \
            EMB_CONNECT3(emb_2d_, __type, _style_edit_t)                                          \
                EMB_SAFE_NAME(tEdit) = {0};                                                       \
            if(NULL != (__widget))                                                                \
                emb_using(const emb_2d_widget_vtable_t *ptTable =                                 \
                          emb_2d_widget_get_vtable((__widget)->tWidgetClass.u8WidgetType),        \
                          ptTable->pfnStyleEditBegin((__widget), &EMB_SAFE_NAME(tEdit)),          \
                          ptTable->pfnStyleEditCommit((__widget), &EMB_SAFE_NAME(tEdit)))         \
                    emb_with(EMB_CONNECT3(emb_2d_, __type, _style_edit_t), &EMB_SAFE_NAME(tEdit))

/**
 * @brief  create a widget and edit its embedded styles in one statement
 * @code
 *   emb_2d_widget_create(container, NULL) {
 *       _->size.width         = 80;
 *       _->size.height        = 40;
 *       _->align              = EMB_2D_ALIGN_CENTER;
 *       _->background.color   = 0x07E0;
 *       _->background.opacity = 255;
 *       _->background.radius  = 8;
 *   }
 *
 *   static emb_2d_widget_t *ptWidget;
 *   emb_2d_widget_create(container, NULL, ptWidget) {
 *       _->size.width         = 40;
 *       _->size.height        = 40;
 *       _->background.opacity = 255;
 *       _->background.radius  = 8;
 *   }
 * @endcode
 */
#define emb_2d_widget_create(...)                                                                 \
            EMB_CONNECT2(EMB_2D_WIDGET_CREATE, EMB_VA_NUM_ARGS(__VA_ARGS__))(__VA_ARGS__)

/**
 * @brief  edit an existing widget's embedded styles in one statement
 * @code
 *   emb_2d_widget_edit(container, ptWidget) {
 *       _->background.radius = 8;
 *   }
 * @endcode
 */
#define emb_2d_widget_edit(__type, __widget)                                                      \
            EMB_CONNECT3(emb_2d_, __type, _style_edit_t)                                          \
                EMB_SAFE_NAME(tEdit) = {0};                                                       \
            emb_using(const emb_2d_widget_vtable_t *ptTable =                                     \
                      emb_2d_widget_get_vtable((__widget)->tWidgetClass.u8WidgetType),            \
                      ptTable->pfnStyleEditBegin((__widget), &EMB_SAFE_NAME(tEdit)),              \
                      ptTable->pfnStyleEditCommit((__widget), &EMB_SAFE_NAME(tEdit)))             \
                emb_with(EMB_CONNECT3(emb_2d_, __type, _style_edit_t), &EMB_SAFE_NAME(tEdit))
/*============================ TYPES =========================================*/
/*============================ GLOBAL VARIABLES ==============================*/
/*============================ LOCAL VARIABLES ===============================*/
/*============================ PROTOTYPES ====================================*/
/*============================ IMPLEMENTATION ================================*/
/*============================ LOCAL IMPLEMENTATION ==========================*/
/*============================ END ===========================================*/
#ifdef   __cplusplus
}
#endif
#endif /* EMB_2D_WIDGET_SUGAR_H */
