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

#ifndef EMB_2D_CONF_H
#define EMB_2D_CONF_H

// <<< Use Configuration Wizard in Context Menu >>>

// <h> Widgets

#ifndef EMB_2D_WIDGET_POOL_SIZE
    // <o> Widget pool size (application slots) <1-65536>
    // <i> Each application widget occupies one slot until it is destroyed.
    // <i> The FPS and widget pool panels each get an extra slot when enabled.
    #define EMB_2D_WIDGET_POOL_SIZE             32
#endif

#ifndef EMB_2D_WIDGET_ENABLE_CONTAINER
    // <q> Enable the Container widget
    #define EMB_2D_WIDGET_ENABLE_CONTAINER      1
#endif

#ifndef EMB_2D_WIDGET_ENABLE_BUTTON
    // <q> Enable the Button widget
    #define EMB_2D_WIDGET_ENABLE_BUTTON         1
#endif

#ifndef EMB_2D_WIDGET_ENABLE_LABEL
    // <q> Enable the Label widget
    // <i> Both the FPS panel and the widget pool panel require this widget.
    #define EMB_2D_WIDGET_ENABLE_LABEL          1
#endif

#ifndef EMB_2D_WIDGET_ENABLE_IMAGE
    // <q> Enable the Image widget
    #define EMB_2D_WIDGET_ENABLE_IMAGE          1
#endif

#ifndef EMB_2D_WIDGET_ENABLE_BAR
    // <q> Enable the Bar widget
    #define EMB_2D_WIDGET_ENABLE_BAR            1
#endif

// </h>

// <h> Fonts

#ifndef EMB_2D_FONT_DEFAULT
    // <y> Default font for labels
    // <i> Enter a font object name such as emb_2d_font_default without quotes or &.
    // <i> Debug panels also use this font.
    #define EMB_2D_FONT_DEFAULT                 emb_2d_font_default
#endif

// </h>

// <h> Color

#ifndef EMB_2D_COLOR_FORMAT
    // <o> Rendering color format
    // <i> Only RGB565 enables color image drawing and RGB565 alpha blending.
    // <i> All options currently use 16-bit pixel storage.
    //     <1=>  Monochrome
    //     <8=>  Grayscale
    //     <16=> RGB565
    //     <24=> RGB888
    //     <32=> ARGB8888
    #define EMB_2D_COLOR_FORMAT                 16
#endif

#ifndef EMB_2D_RGB565_BYTE_SWAP
    // <q> Swap RGB565 bytes (reserved)
    // <i> The current renderer ignores this setting.
    #define EMB_2D_RGB565_BYTE_SWAP             0
#endif

// </h>

// <h> Dirty Regions

#ifndef EMB_2D_DIRTY_REGION_POOL_SIZE
    // <o> Dirty region pool size (entries)
    // <i> Pending and ready regions share this pool. Each entry holds one rectangle.
    #define EMB_2D_DIRTY_REGION_POOL_SIZE       16
#endif

#ifndef EMB_2D_DIRTY_REGION_OPTIMIZE
    // <q> Optimize dirty regions before refresh
    // <i> Discard contained regions, merge regions and trim overlapping edges.
    #define EMB_2D_DIRTY_REGION_OPTIMIZE        1
#endif

#ifndef EMB_2D_ENCLOSURE_MERGE_THRESHOLD
    // <o> Dirty region merge threshold (extra pixels)
    // <i> With optimization enabled, merge two regions if their bounding rectangle
    // <i> covers fewer pixels than the sum of their areas plus this threshold.
    #define EMB_2D_ENCLOSURE_MERGE_THRESHOLD    100
#endif

// </h>

// <h> Rounded Rectangle Masks

#ifndef EMB_2D_MASK_MODE
    // <o> Corner coverage calculation
    //     <0=> Calculate at runtime
    //     <1=> Look up precomputed coverage
    #define EMB_2D_MASK_MODE                    1
#endif

#ifndef EMB_2D_MASK_CACHE_MAX_RADIUS
    // <o> Maximum cached corner radius (pixels) <1-255>
    // <i> In lookup mode, every corner radius must be at or below this limit.
    // <i> A larger limit includes more coverage data in the build.
    #define EMB_2D_MASK_CACHE_MAX_RADIUS        64
#endif

// </h>

// <h> Drawing

#ifndef EMB_2D_DRAW_CHUNK
    // <o> Mask coverage buffer size (pixels) <1-1024>
    // <i> This limits the number of pixels processed per batch.
    // <i> The temporary coverage buffer uses one byte of stack space per pixel.
    #define EMB_2D_DRAW_CHUNK                   64
#endif

// </h>

// <h> Alpha Blending

#ifndef EMB_2D_RGB565_BLEND_FAST
    // <q> Use fast RGB565 blending
    // <i> Use 33 alpha levels instead of 256 for pixels and solid-color spans.
    // <i> These operations bypass the division setting below.
    #define EMB_2D_RGB565_BLEND_FAST            1
#endif

#ifndef EMB_2D_BLEND_USE_DIVISION
    // <q> Divide by 255 when normalizing alpha and color values
    // <i> Disable to use equivalent shifts and additions.
    #define EMB_2D_BLEND_USE_DIVISION           1
#endif

// </h>

// <h> Debug

#ifndef EMB_2D_DEBUG_SHOW_FPS
    // <q> Show application FPS and renderer CPU time (%)
    // <i> The bottom-right panel excludes debug-only frames from the FPS count.
    // <i> CPU measures time spent collecting widgets, drawing and submitting pixels
    // <i> as a percentage of elapsed time. It excludes scheduler waits.
    // <i> Requires the Label widget and emb_get_ticks() in milliseconds.
    #define EMB_2D_DEBUG_SHOW_FPS               0
#endif

#ifndef EMB_2D_DEBUG_SHOW_WIDGET_POOL
    // <q> Show widget pool usage
    // <i> The bottom-left panel displays used slots / application capacity.
    // <i> The count excludes this panel but includes the FPS label when enabled.
    // <i> Requires the Label widget.
    #define EMB_2D_DEBUG_SHOW_WIDGET_POOL       0
#endif

#ifndef EMB_2D_DEBUG_SHOW_DIRTY_REGIONS
    // <q> Outline dirty regions
    // <i> Draw a red border around each refreshed region except debug-only regions.
    #define EMB_2D_DEBUG_SHOW_DIRTY_REGIONS     0
#endif

// </h>

// <<< end of configuration section >>>

#endif /* EMB_2D_CONF_H */
