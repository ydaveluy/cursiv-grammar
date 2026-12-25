// The http extension for VS Code for the Web, such as vscode.dev.
// The WebAssembly server `server/http_lsp.wasm` runs on VS Code's
// WASI host and reads the workspace through it.

import * as vscode from 'vscode';
import { LanguageClient } from 'vscode-languageclient/browser';
import { hasWasiHost, startWasiServer, workspaceUris } from './wasiServer';

const ID = 'http';
const SERVER = 'http_lsp';

let client: LanguageClient | undefined;

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    if (!hasWasiHost('Http')) {
        return;
    }
    const outputChannel = vscode.window.createOutputChannel(ID, { log: true });
    context.subscriptions.push(outputChannel);
    const { uriConverters, mountPoints } = workspaceUris();
    client = new LanguageClient(ID, 'Http',
        () => startWasiServer(context, `${SERVER}.wasm`, outputChannel, mountPoints),
        {
            documentSelector: [{ language: ID }],
            outputChannel,
            uriConverters
        });
    await client.start();
}

export async function deactivate(): Promise<void> {
    const running = client;
    client = undefined;
    await running?.stop();
}
