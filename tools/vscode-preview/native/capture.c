#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include "emb_2d.h"
#include "emb_2d_monitor.h"

/* Part geometry uses the same integer split as emb_2d_bar_fill_end. The
 * indicator borrows opacity and corner radius from the full track. */
static void save_parts(FILE *out, const emb_2d_widget_class_t *widget)
{
#if EMB_2D_WIDGET_ENABLE_BAR
    if (widget->u8WidgetType == EMB_2D_BAR) {
        const emb_2d_bar_t *bar = (const emb_2d_bar_t *)widget;
        const emb_2d_style_background_dsc_t *bg = &bar->tBackground;
        int width = widget->tRegion.tSize.iWidth;
        int range = (int)bar->iMaxValue - bar->iMinValue;
        int fill = 0;
        if (range > 0 && bar->iValue > bar->iMinValue) {
            fill = (MIN(bar->iValue, bar->iMaxValue) - bar->iMinValue) * width / range;
        }
        fprintf(out, ",\"value\":%d,\"min\":%d,\"max\":%d", bar->iValue, bar->iMinValue, bar->iMaxValue);
        if (bg->chOpacity && fill > 0) {
            fprintf(out, ",\"tIndicator\":{\"w\":%d,\"color\":%d,\"opacity\":%d,\"radius\":%d}",
                    fill, bar->tIndicator.tColor, bg->chOpacity, bg->chRadius);
        }
        if (bg->chOpacity && fill < width) {
            fprintf(out, ",\"tBackground\":{\"x\":%d,\"w\":%d,\"color\":%d,\"opacity\":%d,\"radius\":%d}",
                    widget->tRegion.tLocation.iX + fill, width - fill, bg->tColor, bg->chOpacity, bg->chRadius);
        }
    }
#endif
#if EMB_2D_WIDGET_ENABLE_CONTAINER
    if (widget->u8WidgetType == EMB_2D_CONTAINER) {
        const emb_2d_container_t *container = (const emb_2d_container_t *)widget;
        const emb_2d_style_background_dsc_t *bg = &container->tBackground;
        const emb_2d_style_border_dsc_t *border = &container->tBorder;
        if (bg->chOpacity) {
            fprintf(out, ",\"tBackground\":{\"color\":%d,\"opacity\":%d,\"radius\":%d}",
                    bg->tColor, bg->chOpacity, bg->chRadius);
        }
        if (border->chOpacity && border->chWidth) {
            fprintf(out, ",\"tBorder\":{\"color\":%d,\"opacity\":%d,\"thickness\":%d,\"radius\":%d}",
                    border->tColor, border->chOpacity, border->chWidth, bg->chRadius);
        }
    }
#endif
}

/* Append visible, resolved screen rectangles in paint order. Each parent is
 * an earlier record index, never a pointer into the preview process. */
static bool save_widget(FILE *out, const emb_2d_widget_class_t *widget,
                        const emb_2d_region_t *screen, int32_t parent, int32_t *count)
{
    const emb_2d_region_t *r = &widget->tRegion;
    if (!widget->bIsVisible || !emb_2d_region_intersect_get(r, screen, NULL)) {
        return true;
    }
    const int32_t index = (*count)++;
    fprintf(out, "%s{\"x\":%d,\"y\":%d,\"w\":%d,\"h\":%d,\"parent\":%d,\"kind\":%d",
            index ? "," : "", r->tLocation.iX, r->tLocation.iY,
            r->tSize.iWidth, r->tSize.iHeight, (int)parent, widget->u8WidgetType);
    save_parts(out, widget);
    if (fputc('}', out) == EOF) return false;
    const emb_list_t *head = &widget->tChildrenList;
    for (const emb_list_t *node = head->ptNext; node != head; node = node->ptNext) {
        const emb_2d_widget_class_t *child = list_entry(node, emb_2d_widget_class_t, tTreeNode);
        if (!save_widget(out, child, screen, index, count)) return false;
    }
    return true;
}

/* Keep application printf output separate from the little-endian RGB565 frame. */
static void save_frame(const emb_2d_display_t *display)
{
    const uint32_t size[] = { EMB_2D_MONITOR0_WIDTH, EMB_2D_MONITOR0_HEIGHT };
    const size_t count = (size_t)size[0] * size[1];
    const emb_2d_color_t *pixels = emb_2d_monitor0_get_framebuffer();
    const emb_2d_region_t screen = { .tSize = display->tScreenPixels };
    int32_t widgets = 0;
    _Static_assert(sizeof(*pixels) == 2, "Preview requires RGB565");
    FILE *out = fopen("frame.bin", "wb");
    if (!out || fwrite(size, sizeof(size), 1, out) != 1 ||
        fwrite(pixels, sizeof(*pixels), count, out) != count ||
        fputc('[', out) == EOF ||
        !save_widget(out, &display->ptRoot->tWidgetClass, &screen, -1, &widgets) ||
        fputc(']', out) == EOF || ferror(out) || fclose(out)) {
        perror("frame.bin");
        _exit(1);
    }
}

/* GNU ld --wrap leaves both the application's main and the library intact. */
extern emb_2d_fsm_t __real_emb_2d_scheduler_handle(emb_2d_display_t *display);

emb_2d_fsm_t __wrap_emb_2d_scheduler_handle(emb_2d_display_t *display)
{
    emb_2d_fsm_t result = __real_emb_2d_scheduler_handle(display);
    if (result == FSM_OK) {
        save_frame(display);
        _exit(0);
    }
    return result;
}

/* A finite demo can also simply build the scene and return from main. */
static void flush_on_return(void)
{
    emb_2d_display_t *display = emb_2d_display_get_default();
    if (display) {
        while (__real_emb_2d_scheduler_handle(display) != FSM_OK) {}
        save_frame(display);
    }
}

__attribute__((constructor)) static void register_capture(void)
{
    atexit(flush_on_return);
}
