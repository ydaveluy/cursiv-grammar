// The modula2pim4 extension for VS Code for the Web, such as vscode.dev.
// The WebAssembly server `server/modula2pim4_lsp.wasm` runs on VS Code's
// WASI host and reads the workspace through it.

import * as vscode from 'vscode';
import { LanguageClient } from 'vscode-languageclient/browser';
import { hasWasiHost, startWasiServer, workspaceUris } from './wasiServer';

const ID = 'modula2pim4';
const SERVER = 'modula2pim4_lsp';

let client: LanguageClient | undefined;

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    if (!hasWasiHost('Modula2pim4')) {
        return;
    }
    const outputChannel = vscode.window.createOutputChannel(ID, { log: true });
    context.subscriptions.push(outputChannel);
    const { uriConverters, mountPoints } = workspaceUris();
    client = new LanguageClient(ID, 'Modula2pim4',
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
