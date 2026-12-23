const vscode = acquireVsCodeApi();
const el = id => document.getElementById(id);
const canvas = el('screen');
const view = el('view');
const saved = vscode.getState() || {};
let fit = saved.fit ?? true;
let scale = saved.scale || 1;
let bytes;
let frame;
let widgets = [];
let selected = -1;
let part;
let interactive = true;
let revision;
let activePointer;

function resize() {
    if (!frame) return;
    if (fit) {
        // Allow for stage padding and the display bezel.
        scale = Math.min((view.clientWidth - 72) / frame.width, (view.clientHeight - 72) / frame.height);
    }
    scale = Math.min(8, Math.max(0.1, scale));
    canvas.style.width = (frame.width * scale) + 'px';
    canvas.style.height = (frame.height * scale) + 'px';
    el('zoom').textContent = Math.round(scale * 100) + '%';
    el('fit').setAttribute('aria-pressed', fit);
    el('plus').disabled = scale >= 8;
    el('minus').disabled = scale <= 0.1;
    vscode.setState({ fit, scale });
    showSelection();
}

// Scale once into the actual display pixels. Every row shares the same column
// lookup, even when a source boundary falls exactly between two display pixels.
function paint() {
    const { width, height } = canvas;
    if (!frame || !width || !height) return;
    const context = canvas.getContext('2d');
    const pixels = new Uint32Array(frame.data.buffer);
    const columns = Uint32Array.from({ length: width }, (_, x) => Math.floor((x + 0.5) * frame.width / width));
    // Reuse a strip so large zoom factors don't require a second full canvas.
    const strip = context.createImageData(width, Math.min(height, 128));
    const output = new Uint32Array(strip.data.buffer);
    for (let top = 0; top < height; top += strip.height) {
        const rows = Math.min(strip.height, height - top);
        for (let y = 0; y < rows; y++) {
            const src = Math.floor((top + y + 0.5) * frame.height / height) * frame.width;
            for (let x = 0; x < width; x++) output[y * width + x] = pixels[src + columns[x]];
        }
        context.putImageData(strip, 0, top, 0, 0, width, rows);
    }
}

function zoom(value) {
    fit = value === 'fit';
    if (!fit) scale = value;
    resize();
    view.scrollLeft = (view.scrollWidth - view.clientWidth) / 2;
    view.scrollTop = (view.scrollHeight - view.clientHeight) / 2;
}

new ResizeObserver(() => { if (fit) resize(); }).observe(view);
new ResizeObserver(([entry]) => {
    const pixels = entry.devicePixelContentBoxSize[0];
    if (!pixels.inlineSize || !pixels.blockSize) return;
    canvas.width = pixels.inlineSize;
    canvas.height = pixels.blockSize;
    paint();
}).observe(canvas, { box: 'device-pixel-content-box' });
el('plus').onclick = () => zoom(scale * 1.25);
el('minus').onclick = () => zoom(scale / 1.25);
el('zoom').onclick = () => zoom(1);
el('fit').onclick = () => zoom('fit');
for (const type of ['open', 'refresh', 'pick', 'problem']) {
    el(type).onclick = () => vscode.postMessage({ type });
}
function setMode(interact) {
    if (interactive === interact) return;
    cancelPointer();
    interactive = interact;
    el('interact').setAttribute('aria-pressed', interactive);
    el('inspect').setAttribute('aria-pressed', !interactive);
    el('marks').hidden = interactive;
    el('pixel').hidden = true;
    el('format').textContent = frame ? 'RGB565' : '';
    selected = -1;
    part = undefined;
    showSelection();
    vscode.postMessage({ type: 'mode', interactive });
}
el('interact').onclick = () => setMode(true);
el('inspect').onclick = () => setMode(false);
view.addEventListener('wheel', event => {
    if (!event.ctrlKey) return;
    event.preventDefault();
    zoom(scale * (event.deltaY < 0 ? 1.25 : 0.8));
}, { passive: false });
window.addEventListener('keydown', event => {
    if (event.key === 'Escape') {
        if (!part) selected = -1;
        part = undefined;
        showSelection();
    }
    if (event.ctrlKey || event.metaKey || event.altKey) return;
    const id = { '+': 'plus', '=': 'plus', '-': 'minus', '0': 'zoom', f: 'fit', r: 'refresh' }[event.key];
    if (id) el(id).click();
});

function rgb565(offset) {
    return bytes.charCodeAt(offset) | (bytes.charCodeAt(offset + 1) << 8);
}

function pointer(event) {
    const rect = canvas.getBoundingClientRect();
    return {
        x: (event.clientX - rect.left) * frame.width / rect.width,
        y: (event.clientY - rect.top) * frame.height / rect.height,
    };
}

function contains(r, p) {
    return p.x >= r.x && p.x < r.x + r.w && p.y >= r.y && p.y < r.y + r.h;
}

function hit(p) {
    // The topmost painted widget wins. Ignore the display root.
    return widgets.findLastIndex(r => r.parent >= 0 && contains(r, p));
}

function partAt(widget, p) {
    if (!widget) return;
    const border = widget.tBorder?.thickness;
    if (border && Math.min(p.x - widget.x, widget.x + widget.w - p.x,
        p.y - widget.y, widget.y + widget.h - p.y) < border) return 'tBorder';
    for (const name of ['tIndicator', 'tBackground']) {
        if (widget[name] && contains({ ...widget, ...widget[name] }, p)) return name;
    }
}

function showSelection() {
    const widget = widgets[selected];
    const style = widget?.[part];
    el('details').hidden = !style;
    if (!style) {
        part = undefined;
    } else {
        const r = { ...widget, ...style };
        const bar = widget.value !== undefined;
        const button = widget.focused !== undefined;
        el('owner').textContent = bar ? 'Bar' : button ? 'Button' : 'Container';
        el('part').textContent = part;
        el('position').textContent = r.x + ', ' + r.y;
        el('extent').textContent = r.w + ' × ' + r.h;
        el('value').textContent = bar ? widget.value + '  [' + widget.min + '–' + widget.max + ']'
            : style.thickness ? '边宽 ' + style.thickness + ' px' : '';
        const color = style.color;
        el('color').textContent = '0x' + color.toString(16).padStart(4, '0').toUpperCase();
        el('chip').style.background = 'rgb(' + [(color >> 11) * 255 / 31,
            ((color >> 5) & 63) * 255 / 63, (color & 31) * 255 / 31].join(',') + ')';
        el('opacity').textContent = style.opacity;
        el('radius').textContent = style.radius + ' px';
        el('source').textContent = part === 'tIndicator' ? '透明度和圆角沿用 tBackground' :
            bar ? '尺寸为未填充区域的可见大小' : widget.focused ? '焦点样式' : '';
        el('details').classList.toggle('high', r.y + r.h / 2 > frame.height / 2);
    }
    inspect();
}

el('owner').onclick = () => {
    part = undefined;
    showSelection();
};

function box(node, x, y, w, h) {
    node.hidden = false;
    const unit = 1 / (window.devicePixelRatio || 1);
    const left = Math.round(x / unit) * unit;
    const top = Math.round(y / unit) * unit;
    const right = Math.round((x + w) / unit) * unit;
    const bottom = Math.round((y + h) / unit) * unit;
    Object.assign(node.style, {
        left: left + 'px', top: top + 'px',
        width: Math.max(0, right - left) + 'px',
        height: Math.max(0, bottom - top) + 'px',
    });
}

function badge(node, text, x, y, occupied) {
    node.hidden = false;
    node.textContent = text;
    const w = node.offsetWidth;
    const h = node.offsetHeight;
    const size = canvas.getBoundingClientRect();
    const clampX = left => Math.max(2, Math.min(left, size.width - w - 2));
    const clampY = top => Math.max(2, Math.min(top, size.height - h - 2));
    const left = clampX(x - w / 2);
    const top = clampY(y - h / 2);
    // Short margins may put several labels at the same point.
    const candidates = [[left, top]];
    for (const rect of occupied) {
        candidates.push([left, clampY(rect.top - h - 3)], [left, clampY(rect.bottom + 3)],
            [clampX(rect.left - w - 3), top], [clampX(rect.right + 3), top]);
    }
    const delta = ([a, b]) => (a - left) ** 2 + (b - top) ** 2;
    const [a, b] = candidates.sort((a, b) => delta(a) - delta(b)).find(([x, y]) =>
        occupied.every(r => x + w + 2 <= r.left || x >= r.right + 2 || y + h + 2 <= r.top || y >= r.bottom + 2)
    ) || candidates[0];
    node.style.left = a + 'px';
    node.style.top = b + 'px';
    occupied.push({ left: a, top: b, right: a + w, bottom: b + h });
}

function inspect(p) {
    for (const id of ['selection', 'dimension', 'measure', 'hover']) el(id).hidden = true;
    if (!frame || interactive) return;
    const rect = canvas.getBoundingClientRect();
    const sx = rect.width / frame.width;
    const sy = rect.height / frame.height;
    const widget = widgets[selected];
    const r = part ? { ...widget, ...widget[part], parent: selected } : widget;
    if (!r) {
        const hover = p && widgets[hit(p)];
        if (hover) box(el('hover'), hover.x * sx, hover.y * sy, hover.w * sx, hover.h * sy);
        return;
    }
    box(el('selection'), r.x * sx, r.y * sy, r.w * sx, r.h * sy);
    const cx = (r.x + r.w / 2) * sx;
    const cy = (r.y + r.h / 2) * sy;
    const top = r.y * sy;
    const bottom = (r.y + r.h) * sy;
    const below = bottom + 30 <= rect.height;
    const occupied = [];
    badge(el('dimension'), r.w + ' × ' + r.h, cx, below ? bottom + 18 : top - 18, occupied);
    if (!p) return;

    // Pick a single reference rectangle for all four measurements.
    const screen = { x: 0, y: 0, w: frame.width, h: frame.height };
    const margins = rect => [(p.x - rect.x) * sx, (rect.x + rect.w - p.x) * sx,
        (p.y - rect.y) * sy, (rect.y + rect.h - p.y) * sy];
    const atScreen = Math.min(...margins(screen)) <= 6;
    if (!atScreen && Math.min(...margins(r)) > 6) return;
    const parent = widgets[r.parent];
    const target = !atScreen && parent && contains(parent, p) ? parent : screen;
    el('measure').hidden = false;
    box(el('target'), target.x * sx, target.y * sy, target.w * sx, target.h * sy);
    function guide(id, start, end, horizontal) {
        const line = el(id);
        const size = Math.abs(end - start);
        if (size === 0) {
            line.hidden = true;
            line.nextElementSibling.hidden = true;
            return;
        }
        const mid = (start + end) / 2;
        if (horizontal) {
            box(line, Math.min(start, end) * sx, cy, size * sx, 1);
            const pad = size * sx < 20 ? (id === 'left' ? -14 : 14) : 0;
            badge(line.nextElementSibling, size, mid * sx + pad, cy + (below ? 14 : -14), occupied);
        } else {
            box(line, cx, Math.min(start, end) * sy, 1, size * sy);
            const pad = size * sy < 22 ? (id === 'top' ? -16 : 16) : 0;
            const offset = pad ? 50 : 22;
            badge(line.nextElementSibling, size, cx + (cx + offset + 20 < rect.width ? offset : -offset),
                mid * sy + pad, occupied);
        }
    }
    guide('left', r.x, target.x, true);
    guide('right', r.x + r.w, target.x + target.w, true);
    guide('top', r.y, target.y, false);
    guide('bottom', r.y + r.h, target.y + target.h, false);
}

function sendPointer(action, event) {
    const p = event ? pointer(event) : { x: 0, y: 0 };
    vscode.postMessage({ type: 'pointer', revision, action, x: Math.floor(p.x), y: Math.floor(p.y) });
}

function cancelPointer() {
    if (activePointer === undefined) return;
    const id = activePointer;
    activePointer = undefined;
    if (canvas.hasPointerCapture(id)) canvas.releasePointerCapture(id);
    sendPointer('c');
}

canvas.onpointerdown = event => {
    if (!interactive || !frame || activePointer !== undefined || event.button !== 0) return;
    activePointer = event.pointerId;
    canvas.setPointerCapture(activePointer);
    sendPointer('d', event);
};
canvas.onpointerup = event => {
    if (!interactive || activePointer !== event.pointerId) return;
    activePointer = undefined;
    sendPointer('u', event);
};
canvas.onlostpointercapture = canvas.onpointercancel = event => {
    if (activePointer === event.pointerId) cancelPointer();
};
window.addEventListener('blur', cancelPointer);

view.onclick = event => {
    if (interactive) return;
    selected = event.target === canvas ? hit(pointer(event)) : -1;
    part = undefined;
    showSelection();
};
canvas.ondblclick = event => {
    if (interactive) return;
    part = partAt(widgets[selected], pointer(event));
    el('format').textContent = 'RGB565';
    showSelection();
};
canvas.onpointermove = event => {
    if (interactive) {
        if (activePointer === event.pointerId) sendPointer('m', event);
        return;
    }
    const p = pointer(event);
    inspect(p);
    const target = partAt(widgets[hit(p)], p);
    el('format').textContent = target && target !== part ? '双击 ' + target : 'RGB565';
    const x = Math.floor(p.x);
    const y = Math.floor(p.y);
    const color = rgb565((y * frame.width + x) * 2);
    el('pixel').textContent = x + ', ' + y + '  ·  0x' + color.toString(16).padStart(4, '0').toUpperCase();
    el('pixel').hidden = false;
};
canvas.onpointerleave = () => {
    if (interactive) return;
    el('pixel').hidden = true;
    el('format').textContent = 'RGB565';
    inspect();
};

function draw({ width, height, pixels, widgets: next }, update = false) {
    if (next[selected]?.kind !== widgets[selected]?.kind || next[selected]?.parent !== widgets[selected]?.parent) {
        selected = -1;
    }
    widgets = next;
    bytes = atob(pixels);
    if (frame?.width !== width || frame.height !== height) frame = new ImageData(width, height);
    for (let input = 0, output = 0; input < bytes.length; input += 2, output += 4) {
        const color = rgb565(input);
        const red = color >> 11;
        const green = (color >> 5) & 63;
        const blue = color & 31;
        frame.data[output] = (red << 3) | (red >> 2);
        frame.data[output + 1] = (green << 2) | (green >> 4);
        frame.data[output + 2] = (blue << 3) | (blue >> 2);
        frame.data[output + 3] = 255;
    }
    if (update) return paint();
    el('device').hidden = false;
    el('size').textContent = width + ' × ' + height;
    el('format').textContent = 'RGB565';
    resize();
    // A new frame at the same zoom does not trigger ResizeObserver.
    paint();
}

window.addEventListener('message', ({ data }) => {
    const status = el('status');
    if (data.type === 'reset') {
        cancelPointer();
        selected = -1;
        widgets = [];
        showSelection();
        el('pixel').hidden = true;
        el('device').hidden = true;
        el('size').textContent = 'MONITOR 0';
        el('format').textContent = '';
        el('error').hidden = true;
    } else if (data.type === 'building') {
        cancelPointer();
        el('entry').textContent = el('entry').title = data.entry;
        el('empty').hidden = !el('device').hidden;
        status.className = 'busy';
        status.textContent = '编译中…';
    } else if (data.type === 'diagnostic') {
        el('empty').hidden = true;
        el('error').hidden = false;
        el('problem').textContent = data.location;
        el('message').textContent = data.message;
        status.className = 'failed';
        status.textContent = el('device').hidden ? '预览失败' : '显示上一帧';
    } else if (data.type === 'update') {
        if (interactive && data.revision === revision) draw(data, true);
    } else if (data.type === 'frame') {
        revision = data.revision;
        el('empty').hidden = el('error').hidden = true;
        draw(data);
        status.className = '';
        status.textContent = data.elapsed + ' ms';
        status.title = '编译和渲染耗时';
    }
});
vscode.postMessage({ type: 'ready' });
