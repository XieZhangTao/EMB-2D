const assert = require('node:assert/strict');
const path = require('node:path');
const test = require('node:test');
const { Compiler, hasMain, pages } = require('../compiler');

const page = ({ color = '0x00BAADu', extra = '' } = {}) => `#include "emb_2d.h"
#include "emb_2d_monitor.h"

int main(void)
{
    emb_2d_init();
    emb_2d_monitor0_init();
    emb_2d_display_t *ptDisplay = emb_2d_display_get_default();

    emb_2d_widget_t *ptPage = NULL;
    emb_2d_widget_create(container, NULL, ptPage)
    {
        _->pos.x = 120;
        _->pos.y = 160;
        _->size.width = 4;
        _->size.height = 4;
        _->background.color = ${color};
        _->background.opacity = 255;
    }
    emb_2d_widget_edit(container, ptPage)
    {
        _->border.color = 0xFFFFu;
        _->border.opacity = 255;
        _->border.width = 1;
    }
    emb_2d_widget_attach_to_root(ptPage, ptDisplay->ptRoot);
${extra}
    while (1)
    {
        emb_2d_scheduler_step(ptDisplay);
    }
    return 0;
}
`;

const sibling = `    emb_2d_widget_t *ptScreen = emb_2d_display_get_default_root();
    emb_2d_widget_create(container, ptScreen)
    {
        _->size.width = 2;
        _->size.height = 2;
        _->background.color = 0x07E0u;
        _->background.opacity = 255;
    }
`;

const bare = `#include "emb_2d.h"
#include "emb_2d_monitor.h"

int main(void)
{
    emb_2d_init();
    emb_2d_display_t *ptDisplay = emb_2d_monitor0_init();

    while (1)
    {
        emb_2d_scheduler_step(ptDisplay);
    }
    return 0;
}
`;

const widgets = ({ text = '中', value = 50 } = {}) => `#include "emb_2d.h"
#include "emb_2d_monitor.h"
#include "preview-image.h"

EMB_2D_FONT_DECLARE(preview_font)

int main(void)
{
    emb_2d_init();
    emb_2d_display_t *display = emb_2d_monitor0_init();
    emb_2d_widget_t *bar = NULL;
    emb_2d_widget_create(bar, display->ptRoot, bar) {
        _->pos.x = 20;
        _->pos.y = 20;
        _->size.width = 8;
        _->size.height = 4;
        _->background.color = 0xF800;
        _->background.opacity = 255;
        _->indicator.color = 0x07E0;
    }
    emb_2d_widget_edit(bar, bar) { _->value = ${value}; }

    emb_2d_widget_t *label = NULL;
    emb_2d_widget_create(label, NULL, label) {
        _->pos.x = 40;
        _->pos.y = 20;
        _->background.color = 0x001F;
        _->background.opacity = 255;
        _->font = &preview_font;
        _->text = "${text}";
    }
    emb_2d_widget_attach_to_root(label, display->ptRoot);
    emb_2d_widget_edit(label, label) { _->color = 0xFFE0; }

    emb_2d_widget_t *image = NULL;
    emb_2d_widget_create(image, NULL, image) {
        _->pos.x = 60;
        _->pos.y = 20;
        _->image = &preview_image;
    }
    emb_2d_widget_attach_to_root(image, display->ptRoot);
    emb_2d_widget_edit(image, image) { _->mask = &preview_mask; }
    return 0;
}
`;

const fontSource = `#include "font/emb_2d_font.h"
static const uint8_t bitmaps[] = {0x80, 0x40};
static const emb_2d_font_glyph_t glyphs[] = {
    {0x41, 0, 2, 1, 0, 1, 2},
    {0x4e2d, 1, 2, 1, 0, 1, 2},
};
const emb_2d_font_t preview_font = {
    .ptGlyphs = glyphs, .wGlyphCount = 2, .pchBitmaps = bitmaps,
    .chBpp = 1, .chLineHeight = 1, .chBaseline = 1,
};
`;
const imageHeader = `#include "emb_2d_image_dsc.h"
#define PREVIEW_COLOR 0xff0000ff
extern const emb_2d_image_dsc_t preview_image;
extern const emb_2d_image_dsc_t preview_mask;
`;
const imageSource = `#include "emb_2d_monitor.h"
#include "preview-image.h"
static const uint8_t pixels[] = {0x50};
static const uint8_t mask[] = {255, 0};
static const uint32_t palette[] = {0, PREVIEW_COLOR};
const emb_2d_image_dsc_t preview_image = {
    .pvData = pixels, .pwPalette = palette, .hwPaletteCount = 2,
    .tSize = {2, 1}, .chFormat = EMB_2D_IMAGE_I2,
};
const emb_2d_image_dsc_t preview_mask = {
    .pvData = mask, .tSize = {2, 1}, .chFormat = EMB_2D_IMAGE_A8,
};
`;

const workspace = path.resolve(__dirname, '../../..');
const entry = 'pc/main.c';
const asset = name => path.join(workspace, 'pc', name);
const pixel = (frame, x, y) => {
    assert.ok(frame.pixels, JSON.stringify(frame.diagnostic));
    return Buffer.from(frame.pixels, 'base64').readUInt16LE((y * frame.width + x) * 2);
};

test('entry detection ignores prototypes, comments and calls', () => {
    assert.ok(!hasMain('int main(void); /* main() {} */ void helper() { main(); }'));
    assert.deepEqual(pages(new Map([['dir/sample.c', bare], ['test.h', bare], ['helper.c', '']])), ['dir/sample.c']);
});

test('native PC preview', { timeout: 90000 }, async t => {
    const compiler = new Compiler(workspace);
    t.after(() => compiler.dispose());
    const render = (source, files = {}) => compiler.render(entry, { [asset('main.c')]: source, ...files });
    const initial = await render(page());
    assert.equal(pixel(initial, 120, 160), 0xFFFF);
    assert.equal(pixel(initial, 121, 161), 0xBAAD);
    assert.equal(pixel(initial, 0, 0), 0);
    assert.deepEqual(initial.widgets[1], { x: 120, y: 160, w: 4, h: 4, parent: 0, kind: 0,
        tBackground: { color: 0xBAAD, opacity: 255, radius: 0 },
        tBorder: { color: 0xffff, opacity: 255, thickness: 1, radius: 0 } });
    const nested = await render(page({ extra: `
    emb_2d_widget_create(bar, ptPage) {
        _->size.width = 2;
        _->size.height = 2;
        _->align = EMB_2D_ALIGN_CENTER;
    }
    emb_2d_widget_create(container, ptPage) {
        _->size.width = 2;
        _->size.height = 2;
        _->visible = false;
    }` }));
    assert.deepEqual(nested.widgets.slice(2), [{ x: 121, y: 161, w: 2, h: 2, parent: 1, kind: 4,
        value: 50, min: 0, max: 100 }]);
    assert.equal((await render(page())).pixels, initial.pixels);
    const interactive = `#include "emb_2d.h"
#include "emb_2d_monitor.h"
#include <stdio.h>
int main(void) {
    puts("Application output does not corrupt frames");
    emb_2d_init();
    emb_2d_display_t *display = emb_2d_monitor0_init();
    emb_2d_widget_t *bar = NULL;
    emb_2d_widget_create(bar, display->ptRoot, bar) {
        _->pos.x = 20;
        _->pos.y = 200;
        _->size.width = 101;
        _->size.height = 10;
        _->background.color = 0xffff;
        _->background.opacity = 255;
        _->indicator.color = 0x07e0;
    }
    emb_2d_widget_t *button = NULL;
    emb_2d_widget_create(button, display->ptRoot, button) {
        _->size.width = 40;
        _->size.height = 40;
        _->align = EMB_2D_ALIGN_CENTER;
        _->background.color = 0xffff;
        _->background.opacity = 255;
        _->focus.background_color = 0xf800;
        _->focus.border_color = 0x07e0;
        _->focus.border_width = 2;
        _->focus.outline_color = 0x001f;
        _->focus.outline_width = 2;
        _->focus.outline_padding = 1;
    }
    while (1) {
        emb_2d_scheduler_step(display);
    }
}`;
    const demo = await render(interactive);
    assert.equal(pixel(demo, 120, 160), 0xffff);
    const step = command => compiler.player.read(command);
    assert.equal(await step('n'), null);
    assert.equal(demo.widgets[2].focused, false);
    assert.equal(await step('d 120 160'), null);
    assert.equal(await step('u 120 160'), null);
    assert.equal((await step('d 20 205')).widgets[1].value, 0);
    const drag = await step('m 95 205');
    assert.equal(drag.widgets[1].value, 75);
    assert.equal(pixel(drag, 94, 205), 0x07e0);
    assert.equal((await step('u 300 205')).widgets[1].value, 100);

    const normal = await render(interactive.replace('emb_2d_scheduler_step(display);', `
        if (emb_2d_scheduler_step(display) == FSM_OK) {
            emb_2d_widget_edit(button, button) { _->focused = !_->focused; }
        }`));
    assert.equal(pixel(normal, 120, 160), 0xffff);
    const focused = await step('n');
    assert.equal(focused.widgets[2].focused, true);
    assert.equal(pixel(focused, 120, 160), 0xf800);
    assert.equal(pixel(focused, 100, 160), 0x07e0);
    assert.equal(pixel(focused, 99, 160), 0);
    assert.equal(pixel(focused, 97, 160), 0x001f);
    assert.equal(pixel(focused, 120, 137), 0x001f);
    assert.equal(pixel(focused, 120, 182), 0x001f);
    assert.equal((await step('n')).pixels, normal.pixels);

    // An oversized intermediate parent must still respect the 4x4 grandparent.
    // Both the button body and its outline extend across that boundary.
    const clipped = await render(page({ extra: `
    emb_2d_widget_t *inner = NULL, *button = NULL;
    emb_2d_widget_create(container, ptPage, inner) {
        _->size.width = _->size.height = 8;
        _->align = EMB_2D_ALIGN_CENTER;
    }
    emb_2d_widget_create(button, inner, button) {
        _->size.width = _->size.height = 4;
        _->align = EMB_2D_ALIGN_CENTER;
        _->offsetx = 2;
        _->background.opacity = 255;
        _->focused = true;
        _->focus.background_color = 0xf800;
        _->focus.outline_width = 3;
        _->focus.outline_color = 0x001f;
    }
    while (emb_2d_scheduler_step(ptDisplay) != FSM_OK) {}
    emb_2d_widget_edit(button, button) { _->focus.outline_color = 0x07e0; }
    while (emb_2d_scheduler_step(ptDisplay) != FSM_OK) {}
    emb_2d_widget_edit(button, button) { _->focus.outline_width = 1; }
    while (emb_2d_scheduler_step(ptDisplay) != FSM_OK) {}
    emb_2d_widget_edit(container, ptPage) { _->pos.x = 80; _->pos.y = 120; }
    while (emb_2d_scheduler_step(ptDisplay) != FSM_OK) {}
    emb_2d_widget_edit(container, ptPage) { _->visible = false; }
    ` }));
    assert.equal(pixel(clipped, 120, 161), 0x001f);
    assert.equal(pixel(clipped, 123, 161), 0xf800);
    for (const [x, y] of [[119, 161], [124, 161], [122, 159], [122, 164]]) {
        assert.equal(pixel(clipped, x, y), 0);
    }
    const recolored = await step('n');
    assert.equal(pixel(recolored, 120, 161), 0x07e0);
    assert.equal(pixel(recolored, 119, 161), 0);
    const shrunk = await step('n');
    assert.equal(pixel(shrunk, 120, 161), 0xffff);
    assert.equal(pixel(shrunk, 121, 161), 0x07e0);
    const moved = await step('n');
    assert.equal(pixel(moved, 121, 161), 0);
    assert.equal(pixel(moved, 81, 121), 0x07e0);
    assert.equal(pixel(moved, 84, 121), 0);
    assert.equal(pixel(await step('n'), 81, 121), 0);

    const animation = await render(interactive.replace('emb_2d_scheduler_step(display);',
        `if (emb_2d_scheduler_step(display) == FSM_OK) {
            emb_2d_widget_edit(bar, bar) { _->value++; }
        }`));
    assert.equal(animation.widgets[1].value, 50);
    assert.equal((await step('n')).widgets[1].value, 51);
    assert.equal((await step('n')).widgets[1].value, 52);
    const missing = await render('#include "no-such-header.h"\n' + page());
    assert.match(missing.diagnostic.message, /no-such-header/);
    assert.equal(missing.diagnostic.file, entry);
    const unresolved = await render('extern int get_color(void);\n' + page({ color: 'get_color()' }));
    assert.match(unresolved.diagnostic.message, /get_color/);
    const edited = await render(page({ color: '0xF800u', extra: sibling }));
    assert.equal(pixel(edited, 121, 161), 0xF800);
    assert.equal(pixel(edited, 0, 0), 0x07E0);
    t.diagnostic('Initial ' + initial.elapsed + ' ms, edit ' + edited.elapsed + ' ms');

    const helper = {
        [asset('my ui/palette.h')]: '#define COLOR 0xFADE',
        [asset('my ui/view.h')]: '#include "palette.h"\nint color(void);',
        [asset('my ui/view.c')]: '#include "view.h"\n#include <string.h>\nint color(void) { return strlen("ok") == 2 ? COLOR : 0; }',
        [asset('extra.c')]: 'static int value(void) { return color(); }',
        [asset('other.c')]: 'int main(void) {return 0;}',
    };
    const multi = '#include "my ui/view.h"\n#include "extra.c"\n' + page({color: 'value()'});
    assert.equal(pixel(await render(multi, helper), 121, 161), 0xFADE);
    helper[asset('my ui/palette.h')] = '#define COLOR 0xCAFE';
    assert.equal(pixel(await render(multi, helper), 121, 161), 0xCAFE);
    helper[asset('my ui/view.h')] += '\nint broken = ;';
    const { diagnostic } = await render(multi, helper);
    assert.equal(diagnostic.file, 'pc/my ui/view.h', diagnostic.message);
    assert.equal(diagnostic.line, 3);

    const resources = {
        [asset('preview-font.c')]: fontSource,
        [asset('preview-image.h')]: imageHeader,
        [asset('preview-image.c')]: imageSource,
    };
    const scene = await render(widgets(), resources);
    assert.deepEqual(scene.widgets.map(r => r.kind), [0, 4, 2, 3]);
    assert.deepEqual(scene.widgets[1].tIndicator, { w: 4, color: 0x07E0, opacity: 255, radius: 0 });
    assert.deepEqual(scene.widgets[1].tBackground, { x: 24, w: 4, color: 0xF800, opacity: 255, radius: 0 });
    assert.equal(pixel(scene, 23, 20), 0x07E0);
    assert.equal(pixel(scene, 24, 20), 0xF800);
    assert.equal(pixel(scene, 40, 20), 0x001F);
    assert.equal(pixel(scene, 41, 20), 0xFFE0);
    assert.equal(pixel(scene, 60, 20), 0x001F);
    assert.equal(pixel(scene, 61, 20), 0);
    const changed = await render(widgets({ text: 'A', value: 75 }), {
        ...resources, [asset('preview-image.h')]: imageHeader.replace('0xff0000ff', '0xffffffff'),
    });
    assert.equal(pixel(changed, 24, 20), 0x07E0);
    assert.equal(changed.widgets[1].tIndicator.w, 6);
    const empty = await render(widgets({ value: -1 }), resources);
    assert.equal(empty.widgets[1].tIndicator, undefined);
    assert.equal(empty.widgets[1].tBackground.w, 8);
    const full = await render(widgets({ value: 110 }), resources);
    assert.equal(full.widgets[1].tIndicator.w, 8);
    assert.equal(full.widgets[1].tBackground, undefined);
    assert.equal(pixel(changed, 40, 20), 0xFFE0);
    assert.equal(pixel(changed, 41, 20), 0x001F);
    assert.equal(pixel(changed, 60, 20), 0xFFFF);
    const loop = await render('int main(void) {for (;;) {}}');
    assert.match(loop.diagnostic.message, /超时/);
    const blank = await render(bare);
    assert.deepEqual(Buffer.from(blank.pixels, 'base64'), Buffer.alloc(blank.width * blank.height * 2));
    assert.equal((await render(page())).pixels, initial.pixels);
});
