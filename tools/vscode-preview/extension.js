const { randomBytes } = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const vscode = require('vscode');
const { Compiler, readProject, pages, hasMain } = require('./compiler');

const relative = (root, name) => path.relative(root, name).replaceAll('\\', '/');
const workspaceFile = (workspace, file) => vscode.Uri.joinPath(workspace.uri, file);

function buffers(workspace) {
    return Object.fromEntries(vscode.workspace.textDocuments
        .filter(doc => doc.isDirty && doc.uri.scheme === 'file' && /\.(c|h|inc|inl)$/i.test(doc.fileName)
            && vscode.workspace.getWorkspaceFolder(doc.uri)?.uri.fsPath === workspace.uri.fsPath)
        .map(doc => [doc.fileName, doc.getText()]));
}

function html(context, webview) {
    const media = name => webview.asWebviewUri(vscode.Uri.joinPath(context.extensionUri, 'media', name)).toString();
    return fs.readFileSync(context.asAbsolutePath('media/index.html'), 'utf8')
        .replaceAll('{{nonce}}', randomBytes(16).toString('hex'))
        .replace('{{origin}}', webview.cspSource)
        .replace('{{css}}', media('preview.css')).replace('{{js}}', media('preview.js'));
}

class Preview {
    constructor(context, diagnostics, workspace, entry) {
        this.diagnostics = diagnostics;
        this.workspace = workspace;
        this.entry = entry;
        this.revision = 0;
        this.interactive = true;
        this.inputs = [];
        this.disposables = [];
        this.panel = vscode.window.createWebviewPanel('emb2d.preview', 'EMB_2D Preview', {
            viewColumn: vscode.window.activeTextEditor ? vscode.ViewColumn.Beside : vscode.ViewColumn.Active,
            preserveFocus: !!vscode.window.activeTextEditor,
        }, {
            enableScripts: true,
            localResourceRoots: [vscode.Uri.joinPath(context.extensionUri, 'media')],
            retainContextWhenHidden: true,
        });
        this.panel.onDidDispose(() => this.dispose(), null, this.disposables);
        this.panel.onDidChangeViewState(() => {
            if (this.panel.visible) this.tick();
            else this.suspend();
        }, null, this.disposables);
        this.panel.webview.onDidReceiveMessage(message => this.receive(message), null, this.disposables);
        this.panel.webview.html = html(context, this.panel.webview);

        const watcher = vscode.workspace.createFileSystemWatcher(
            new vscode.RelativePattern(workspace.uri, '**/*.{c,h,inc,inl}'));
        this.disposables.push(watcher);
        for (const event of [watcher.onDidChange, watcher.onDidCreate, watcher.onDidDelete]) {
            event(() => this.schedule(), null, this.disposables);
        }
        const changed = doc => {
            if (doc.uri.scheme === 'file' && /\.(c|h|inc|inl)$/i.test(doc.fileName)
                && vscode.workspace.getWorkspaceFolder(doc.uri)?.uri.fsPath === workspace.uri.fsPath) {
                this.schedule();
            }
        };
        vscode.workspace.onDidChangeTextDocument(event => {
            if (event.contentChanges.length) changed(event.document);
        }, null, this.disposables);
        vscode.workspace.onDidCloseTextDocument(changed, null, this.disposables);
        vscode.workspace.onDidChangeConfiguration(event => {
            if (event.affectsConfiguration('emb2d.gccPath')) this.schedule();
        }, null, this.disposables);
    }

    async receive({ type, interactive, action, x, y, revision }) {
        switch (type) {
            case 'mode':
                this.interactive = interactive;
                if (!interactive) this.suspend();
                else this.tick();
                break;
            case 'pointer':
                if (!this.interactive || !this.panel.visible || !this.player || revision !== this.revision) break;
                if (!['d', 'm', 'u', 'c'].includes(action) || !Number.isInteger(x) || !Number.isInteger(y)) break;
                if (action === 'm' && this.inputs.at(-1)?.startsWith('m ')) this.inputs.pop();
                this.inputs.push([action, x, y].join(' '));
                this.tick();
                break;
            case 'ready':
            case 'refresh':
                this.schedule(true);
                break;
            case 'pick': {
                const files = await readProject(this.workspace.uri.fsPath, buffers(this.workspace));
                const entry = await vscode.window.showQuickPick(pages(files), { title: '选择预览入口', placeHolder: '包含 main() 的 C 文件' });
                if (entry && !this.disposed) this.select(entry);
                break;
            }
            case 'open':
            case 'problem': {
                const problem = type === 'problem' && this.problem;
                const uri = workspaceFile(this.workspace, problem?.file || this.entry);
                const viewColumn = this.panel.viewColumn === vscode.ViewColumn.One ? vscode.ViewColumn.Two : vscode.ViewColumn.One;
                await vscode.window.showTextDocument(uri, { viewColumn, selection: problem?.range });
                break;
            }
        }
    }

    suspend() {
        clearTimeout(this.clock);
        // Cancel an unfinished gesture before continuing the same C process.
        this.inputs = ['c 0 0'];
        if (this.player) this.player.last = undefined;
    }

    async tick() {
        const player = this.player;
        if (!player || this.stepping || this.disposed || !this.interactive || !this.panel.visible) return;
        clearTimeout(this.clock);
        this.stepping = true;
        const start = Date.now();
        try {
            const frame = await player.read(this.inputs.shift() || 'n');
            if (this.player !== player || this.disposed) return;
            if (!this.interactive || !this.panel.visible) player.last = undefined;
            else if (frame) {
                await this.panel.webview.postMessage({ type: 'update', revision: this.revision, ...frame });
            }
        } catch (error) {
            if (this.player === player && !this.disposed) {
                this.player = undefined;
                this.report({ message: error.message });
                await player.stop();
            }
        } finally {
            this.stepping = false;
            if (this.player && this.interactive && !this.disposed && this.panel.visible) {
                const delay = this.inputs.length ? 0 : Math.max(0, 33 - (Date.now() - start));
                this.clock = setTimeout(() => this.tick(), delay);
            }
        }
    }

    select(entry) {
        if (entry && entry !== this.entry) {
            this.entry = entry;
            this.panel.webview.postMessage({ type: 'reset' });
        }
        this.schedule(true);
    }

    schedule(immediate = false) {
        clearTimeout(this.clock);
        this.player = undefined;
        this.inputs = [];
        this.revision++;
        clearTimeout(this.timer);
        this.timer = setTimeout(() => this.update(), immediate ? 0 : 160);
    }

    async update() {
        if (this.disposed) return;
        if (this.running) {
            this.pending = true;
            return;
        }
        const revision = this.revision;
        const webview = this.panel.webview;
        webview.postMessage({ type: 'building', entry: this.entry });
        const gcc = vscode.workspace.getConfiguration('emb2d', this.workspace.uri).get('gccPath') || 'gcc';
        if (this.compiler?.gcc !== gcc) {
            this.compiler?.dispose().catch(console.error);
            this.compiler = new Compiler(this.workspace.uri.fsPath, gcc);
        }
        this.running = this.compiler.render(this.entry, buffers(this.workspace));
        const response = await this.running;
        this.running = undefined;
        if (this.disposed) return;
        if (revision === this.revision) {
            this.diagnostics.clear();
            this.problem = undefined;
            if (response.diagnostic) {
                this.report(response.diagnostic);
            } else {
                this.player = this.compiler.player;
                webview.postMessage({ type: 'frame', revision, ...response });
                this.tick();
            }
        }
        if (this.pending) {
            this.pending = false;
            this.update();
        }
    }

    report({ file, line = 1, column = 1, message }) {
        if (!this.compiler.files.has(file)) file = this.entry;
        const text = this.compiler.files.get(file)?.split('\n')[line - 1] || '';
        const offset = Buffer.from(text).subarray(0, column - 1).toString().length;
        const start = new vscode.Position(line - 1, offset);
        const range = new vscode.Range(start, start.translate(0, 1));
        this.problem = { file, range };
        const diagnostic = new vscode.Diagnostic(range, message);
        diagnostic.source = 'EMB_2D Preview';
        this.diagnostics.set(workspaceFile(this.workspace, file), [diagnostic]);
        this.panel.webview.postMessage({ type: 'diagnostic', message, location: file + ':' + line + ':' + (offset + 1) });
    }

    dispose() {
        if (this.disposed) return;
        this.disposed = true;
        clearTimeout(this.timer);
        clearTimeout(this.clock);
        for (const disposable of this.disposables) disposable.dispose();
        this.compiler?.controller.abort();
        this.compiler?.player?.child.kill();
        Promise.resolve(this.running).then(() => this.compiler?.dispose()).catch(console.error);
        this.diagnostics.clear();
        this.panel.dispose();
    }
}

function activate(context) {
    let preview;
    const diagnostics = vscode.languages.createDiagnosticCollection('emb2d-preview');
    context.subscriptions.push(diagnostics, { dispose: () => preview?.dispose() });
    context.subscriptions.push(vscode.commands.registerCommand('emb2d.preview', async () => {
        const doc = vscode.window.activeTextEditor?.document;
        const folders = (vscode.workspace.workspaceFolders || []).filter(folder => folder.uri.scheme === 'file'
            && fs.existsSync(workspaceFile(folder, 'pc/emb_2d_conf.h').fsPath)
            && fs.existsSync(workspaceFile(folder, 'src/emb_2d.h').fsPath));
        const workspace = folders.find(folder => doc && folder.uri.fsPath === vscode.workspace.getWorkspaceFolder(doc.uri)?.uri.fsPath)
            || folders[0];
        if (!workspace) {
            vscode.window.showInformationMessage('请打开包含 pc 和 src 的 EMB_2D 工程文件夹。', '打开文件夹')
                .then(item => item && vscode.commands.executeCommand('vscode.openFolder'));
            return;
        }
        const root = workspace.uri.fsPath;
        const active = doc && /\.c$/i.test(doc.fileName) && hasMain(doc.getText())
            ? relative(root, doc.fileName) : undefined;
        const files = await readProject(root, buffers(workspace));
        const candidates = pages(files);
        const selected = candidates.includes(active) ? active : undefined;
        if (preview && !preview.disposed && preview.workspace.uri.fsPath === root) {
            preview.panel.reveal(preview.panel.viewColumn, true);
            preview.select(selected);
            return;
        }
        const entry = selected || (candidates.includes('pc/main.c') ? 'pc/main.c' : candidates[0])
            || (files.has('pc/main.c') && 'pc/main.c');
        if (!entry) {
            vscode.window.showInformationMessage('未找到入口，请在 pc/main.c 中定义 main()。');
            return;
        }
        preview?.dispose();
        preview = new Preview(context, diagnostics, workspace, entry);
    }));
}

module.exports = { activate };
