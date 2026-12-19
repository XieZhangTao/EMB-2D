const { execFile } = require('node:child_process');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');
const { promisify } = require('node:util');
const { setTimeout: delay } = require('node:timers/promises');

const execute = promisify(execFile);
const ignored = /^(?:\.|build$|cmake-build-|CMakeFiles$|node_modules$|graphify-out$|target$|dist$|runtime$|tools$|tests?$|tmp_)/i;
const source = /\.(?:c|h|inc|inl)$/i;
const slash = file => file.replaceAll('\\', '/');

function hasMain(text) {
    return /\bmain\s*\([^;{}]*\)\s*\{/.test(text.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*|"(?:\\.|[^"\\])*"/g, ' '));
}

async function readProject(root, buffers = {}) {
    const files = new Map();
    async function scan(dir) {
        const entries = await fs.readdir(path.join(root, dir), { withFileTypes: true });
        await Promise.all(entries.map(async item => {
            const file = path.posix.join(dir, item.name);
            if (item.isDirectory() && !ignored.test(item.name)) {
                await scan(file);
            } else if (item.isFile() && source.test(file)) {
                files.set(file, await fs.readFile(path.join(root, file), 'utf8'));
            }
        }));
    }
    await scan('');
    for (const [name, text] of Object.entries(buffers)) {
        const file = slash(path.relative(root, name));
        if (source.test(file) && !path.isAbsolute(file) && !file.split('/').slice(0, -1).some(part => ignored.test(part))) {
            files.set(file, text);
        }
    }
    return files;
}

function pages(files) {
    return [...files.keys()].filter(file => /\.c$/i.test(file) && hasMain(files.get(file))).sort();
}

function diagnostic(error, entry) {
    const output = error.stderr?.trim() || error.message;
    const match = output.match(/^(.+?):(\d+):(\d+): (?:fatal )?error: (.+)$/m);
    if (match) {
        return { file: slash(path.normalize(match[1])), line: +match[2], column: +match[3], message: match[4] };
    }
    const link = output.match(/undefined reference to .([^'\r\n]+)'/);
    if (link) return { file: entry, message: '链接失败，找不到 ' + link[1] + ' 的定义。请检查对应的 .c 文件是否参与编译。' };
    return { file: entry, message: output.slice(0, 2000) };
}

// GCC writes makefile dependencies relative to the snapshot, including nested includes.
function dependencies(text) {
    const words = text.replace(/\\\r?\n/g, ' ').split(/(?<!\\)\s+/).slice(1).filter(Boolean);
    return words.map(word => slash(path.normalize(word.replace(/\\([ #])/g, '$1').replaceAll('$$', '$'))));
}

class Compiler {
    constructor(root, gcc = 'gcc') {
        this.root = root;
        this.gcc = gcc;
        this.files = new Map();
        this.objects = new Map();
        this.controller = new AbortController();
    }

    async sync(files) {
        if (!this.dir) {
            this.dir = await fs.mkdtemp(path.join(os.tmpdir(), 'emb2d-'));
            await fs.copyFile(path.join(__dirname, 'native', 'capture.c'), path.join(this.dir, '.capture.c'));
        }
        const changed = new Set();
        for (const name of this.files.keys()) {
            if (!files.has(name)) {
                await fs.rm(path.join(this.dir, name), { force: true });
                changed.add(name);
            }
        }
        for (const [name, text] of files) {
            if (this.files.get(name) === text) continue;
            const dest = path.join(this.dir, name);
            await fs.mkdir(path.dirname(dest), { recursive: true });
            await fs.writeFile(dest, text);
            changed.add(name);
        }
        // New header names can change include precedence even for cached objects.
        if ([...changed].some(name => !this.files.has(name) && !name.endsWith('.c'))) {
            this.objects.clear();
        }
        for (const [name, deps] of this.objects) {
            if (changed.has(name) || deps.some(dep => changed.has(dep))) this.objects.delete(name);
        }
        if (changed.size) this.linkedEntry = undefined;
        this.files = files;
    }

    async run(command, args, timeout = 20000, retries = 3) {
        const options = { cwd: this.dir, windowsHide: true, timeout, signal: this.controller.signal,
            env: { ...process.env, LC_ALL: 'C' } };
        try {
            await execute(command, args, options);
        } catch (error) {
            // Windows can briefly hold the just-linked executable open.
            if (error.code === 'EBUSY' && command !== this.gcc && retries > 0) {
                await delay(100);
                return this.run(command, args, timeout, retries - 1);
            }
            if (error.code === 'ENOENT' && command === this.gcc) {
                throw new Error('找不到 MinGW-w64 GCC。请将 gcc.exe 加入 PATH，或设置 emb2d.gccPath。');
            }
            if (error.killed) throw new Error(command === this.gcc ? '编译超时' : '等待首帧超时，请检查初始化和调度循环。');
            if (command !== this.gcc && !error.stderr) {
                throw new Error('预览程序提前退出，退出码 ' + error.code);
            }
            throw error;
        }
    }

    async build(entry) {
        if (this.linkedEntry === entry) return;
        this.linkedEntry = undefined;
        const flags = ['-std=c11', '-pipe', '-fdiagnostics-color=never', '-fdiagnostics-column-unit=byte',
            '-Ipc', '-Isrc', '-Iexamples/live-preview', '-I.', '-include', 'pc/emb_2d_conf.h'];
        for (const dir of ['core', 'draw', 'font', 'image', 'mask', 'pipeline', 'platform', 'render', 'utility', 'widget']) {
            flags.push('-Isrc/' + dir);
        }
        const included = new Set();
        const sources = [entry, '.capture.c'];
        for (const [file, text] of this.files) {
            if (!/\.c$/i.test(file) || file === entry || file === 'src/platform/emb_2d_monitor.c' || hasMain(text)) continue;
            sources.push(file);
        }

        const compile = async file => {
            if (!this.objects.has(file)) {
                await this.run(this.gcc, [...flags, '-MMD', '-MF', file + '.d', '-c', './' + file, '-o', './' + file + '.o']);
                const deps = dependencies(await fs.readFile(path.join(this.dir, file + '.d'), 'utf8'));
                this.objects.set(file, deps);
            }
            for (const dep of this.objects.get(file)) {
                if (dep !== file && dep.endsWith('.c')) included.add(dep);
            }
        };

        // Some generated resources are #included directly and aren't standalone units.
        await compile(entry);
        const queue = sources.slice(1).filter(file => !included.has(file));
        const failures = new Map();
        const worker = async () => {
            while (queue.length && !this.controller.signal.aborted) {
                const file = queue.shift();
                try {
                    await compile(file);
                } catch (error) {
                    failures.set(file, error);
                }
            }
        };
        await Promise.all(Array.from({ length: Math.min(6, os.availableParallelism()) }, worker));
        this.controller.signal.throwIfAborted();
        const units = sources.filter(file => !included.has(file));
        for (const file of units) {
            if (failures.has(file)) throw failures.get(file);
        }
        await this.run(this.gcc, [...units.map(file => './' + file + '.o'),
            '-Wl,--wrap=emb_2d_scheduler_handle', '-o', 'preview.exe']);
        this.linkedEntry = entry;
    }

    async render(entry, buffers = {}) {
        const start = Date.now();
        try {
            const files = await readProject(this.root, buffers);
            if (!files.has(entry)) throw new Error('找不到入口文件，请重新选择入口。');
            await this.sync(files);
            await this.build(entry);
            const output = path.join(this.dir, 'frame.bin');
            await fs.rm(output, { force: true });
            await this.run(path.join(this.dir, 'preview.exe'), [], 2000);
            const frame = await fs.readFile(output).catch(() => null);
            if (!frame || frame.length < 8) throw new Error('程序未生成画面，请检查 emb_2d_monitor0_init()。');
            const width = frame.readUInt32LE(0);
            const height = frame.readUInt32LE(4);
            const end = 8 + width * height * 2;
            if (!width || !height || frame.length <= end) throw new Error('帧缓冲尺寸异常');
            const widgets = JSON.parse(frame.toString('utf8', end));
            return { width, height, pixels: frame.subarray(8, end).toString('base64'), widgets, elapsed: Date.now() - start };
        } catch (error) {
            return { diagnostic: diagnostic(error, entry) };
        }
    }

    async dispose() {
        this.controller.abort();
        if (this.dir) await fs.rm(this.dir, { recursive: true, force: true, maxRetries: 5 });
    }
}

module.exports = { Compiler, readProject, pages, hasMain };
