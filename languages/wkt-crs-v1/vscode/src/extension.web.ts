// The wktcrsv1 extension for VS Code for the Web, such as vscode.dev.
// The WebAssembly server `server/wktcrsv1_lsp.wasm` runs on VS Code's
// WASI host and reads the workspace through it.

import * as vscode from 'vscode';
import { LanguageClient } from 'vscode-languageclient/browser';
import { hasWasiHost, startWasiServer, workspaceUris } from './wasiServer';

const ID = 'wktcrsv1';
const SERVER = 'wktcrsv1_lsp';

let client: LanguageClient | undefined;

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    if (!hasWasiHost('WktCrsV1')) {
        return;
    }
    const outputChannel = vscode.window.createOutputChannel(ID, { log: true });
    context.subscriptions.push(outputChannel);
    const { uriConverters, mountPoints } = workspaceUris();
    client = new LanguageClient(ID, 'WktCrsV1',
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
