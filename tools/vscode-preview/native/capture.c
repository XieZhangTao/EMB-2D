#include <process.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include "emb_2d.h"
#include "emb_2d_monitor.h"

static FILE *frames;
static emb_2d_widget_class_t *visible[EMB_2D_WIDGET_POOL_SIZE];
static int visible_count;

/* Match the integer split in emb_2d_bar_fill_end_x_exclusive. The indicator
 * borrows opacity and corner radius from the full track. */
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
    const emb_2d_style_background_dsc_t *bg = NULL;
    const emb_2d_style_border_dsc_t *border = NULL;
#if EMB_2D_WIDGET_ENABLE_BUTTON
    emb_2d_style_background_dsc_t focus_bg;
    emb_2d_style_border_dsc_t focus_border;
    if (widget->u8WidgetType == EMB_2D_BUTTON) {
        const emb_2d_button_t *button = (const emb_2d_button_t *)widget;
        bg = &button->tBackground;
        border = &button->tBorder;
        bool focused = (widget->u8StateMask & EMB_2D_STATE_FOCUSED) != 0;
        fprintf(out, ",\"focused\":%s", focused ? "true" : "false");
        if (focused) {
            focus_bg = *bg;
            focus_bg.tColor = button->tFocus.tBackgroundColor;
            focus_border = (emb_2d_style_border_dsc_t){
                .tColor = button->tFocus.tBorderColor,
                .chOpacity = 255,
                .chWidth = button->tFocus.chBorderWidth,
            };
            bg = &focus_bg;
            border = &focus_border;
        }
    }
#endif
#if EMB_2D_WIDGET_ENABLE_CONTAINER
    if (widget->u8WidgetType == EMB_2D_CONTAINER) {
        const emb_2d_container_t *container = (const emb_2d_container_t *)widget;
        bg = &container->tBackground;
        border = &container->tBorder;
    }
#endif
    if (bg && border) {
        if (bg->chOpacity) {
            fprintf(out, ",\"tBackground\":{\"color\":%d,\"opacity\":%d,\"radius\":%d}",
                    bg->tColor, bg->chOpacity, bg->chRadius);
        }
        if (border->chOpacity && border->chWidth) {
            fprintf(out, ",\"tBorder\":{\"color\":%d,\"opacity\":%d,\"thickness\":%d,\"radius\":%d}",
                    border->tColor, border->chOpacity, border->chWidth, bg->chRadius);
        }
    }
}

/* Append visible, resolved screen rectangles in paint order. Each parent is
 * an earlier record index, never a pointer into the preview process. */
static bool save_widget(FILE *out, emb_2d_widget_class_t *widget,
                        const emb_2d_region_t *screen, int parent)
{
    const emb_2d_region_t *r = &widget->tRegion;
    if (!widget->bIsVisible || !emb_2d_region_intersect(r, screen, NULL)) {
        return true;
    }
    if (visible_count >= EMB_2D_WIDGET_POOL_SIZE) return false;
    const int index = visible_count++;
    visible[index] = widget;
    fprintf(out, "%s{\"x\":%d,\"y\":%d,\"w\":%d,\"h\":%d,\"parent\":%d,\"kind\":%d",
            index ? "," : "", r->tLocation.iX, r->tLocation.iY,
            r->tSize.iWidth, r->tSize.iHeight, (int)parent, widget->u8WidgetType);
    save_parts(out, widget);
    if (fputc('}', out) == EOF) return false;
    emb_list_t *head = &widget->tChildrenList;
    for (emb_list_t *node = head->ptNext; node != head; node = node->ptNext) {
        emb_2d_widget_class_t *child = list_entry(node, emb_2d_widget_class_t, tTreeNode);
        if (!save_widget(out, child, screen, index)) return false;
    }
    return true;
}

/* The host reads one RGB565 image and a newline-terminated widget list per step. */
static void save_frame(const emb_2d_display_t *display)
{
    const uint32_t size[] = { EMB_2D_MONITOR0_WIDTH, EMB_2D_MONITOR0_HEIGHT };
    const size_t count = (size_t)size[0] * size[1];
    const emb_2d_color_t *pixels = emb_2d_monitor0_get_framebuffer();
    const emb_2d_region_t screen = { .tSize = display->tScreenPixels };
    visible_count = 0;
    _Static_assert(sizeof(*pixels) == 2, "Preview requires RGB565");
    FILE *out = frames;
    if (fwrite(size, sizeof(size), 1, out) != 1 ||
        fwrite(pixels, sizeof(*pixels), count, out) != count ||
        fputc('[', out) == EOF ||
        !save_widget(out, &display->ptRoot->tWidgetClass, &screen, -1) ||
        fputs("]\n", out) == EOF || ferror(out) || fflush(out)) {
        perror("preview");
        _exit(1);
    }
}

/* Hit-test bars in reverse paint order, including their children. */
static emb_2d_widget_class_t *hit(int x, int y)
{
    if (x < 0 || y < 0 || x >= EMB_2D_MONITOR0_WIDTH || y >= EMB_2D_MONITOR0_HEIGHT) return NULL;
    for (int i = visible_count - 1; i >= 0; --i) {
        emb_2d_widget_class_t *item = visible[i];
        const emb_2d_region_t *r = &item->tRegion;
        if (x < r->tLocation.iX || x >= r->tLocation.iX + r->tSize.iWidth ||
            y < r->tLocation.iY || y >= r->tLocation.iY + r->tSize.iHeight) continue;
        while (item && item->u8WidgetType != EMB_2D_BAR) {
            item = item->ptParent;
        }
        return item && !(item->u8StateMask & EMB_2D_STATE_DISABLED) ? item : NULL;
    }
    return NULL;
}

static void input(char action, int x, int y)
{
    static emb_2d_widget_class_t *held;
    if (action == 'd') {
        held = hit(x, y);
    }
    if (!held) return;
    /* The application can delete or hide the bar between frames. */
    int i = 0;
    while (i < visible_count && visible[i] != held) ++i;
    if (i == visible_count || held->u8WidgetType != EMB_2D_BAR) {
        held = NULL;
        return;
    }
    emb_2d_widget_t *widget = (emb_2d_widget_t *)held;
    if (action == 'u' || action == 'c') held = NULL;
#if EMB_2D_WIDGET_ENABLE_BAR
    if (action != 'c' && !(widget->tWidgetClass.u8StateMask & EMB_2D_STATE_DISABLED)) {
        const emb_2d_region_t *r = &widget->tWidgetClass.tRegion;
        const int span = r->tSize.iWidth - 1;
        const int range = (int)widget->tBar.iMaxValue - widget->tBar.iMinValue;
        if (span <= 0 || range <= 0) return;
        const int pos = MIN(MAX(x - r->tLocation.iX, 0), span);
        emb_2d_widget_edit(bar, widget) {
            _->value = widget->tBar.iMinValue + (pos * range + span / 2) / span;
        }
    }
#endif
}

/* Back pressure is deliberate. While paused the host sends no commands and
 * the application waits here, with its original main stack and callbacks. */
static void exchange(emb_2d_display_t *display)
{
    save_frame(display);
    char command[64];
    if (!fgets(command, sizeof(command), stdin)) _exit(0);
    char action;
    int x, y;
    if (sscanf(command, "%c %d %d", &action, &x, &y) == 3) input(action, x, y);
}

/* GNU ld --wrap leaves both the application's main and the library intact. */
extern emb_2d_fsm_t __real_emb_2d_scheduler_step(emb_2d_display_t *display);

emb_2d_fsm_t __wrap_emb_2d_scheduler_step(emb_2d_display_t *display)
{
    emb_2d_fsm_t result = __real_emb_2d_scheduler_step(display);
    if (result == FSM_OK) {
        exchange(display);
    }
    return result;
}

/* A finite demo can also simply build the scene and return from main. */
static void flush_on_return(void)
{
    emb_2d_display_t *display = emb_2d_display_get_default();
    if (display) {
        for (;;) {
            while (__real_emb_2d_scheduler_step(display) != FSM_OK) {}
            exchange(display);
        }
    }
}

__attribute__((constructor)) static void register_capture(void)
{
    /* Reserve the binary pipe before main; application printf goes to stderr. */
    int fd = _dup(_fileno(stdout));
    if (fd < 0 || _dup2(_fileno(stderr), _fileno(stdout)) ||
        _setmode(fd, _O_BINARY) < 0 || !(frames = _fdopen(fd, "wb"))) _exit(1);
    atexit(flush_on_return);
}
