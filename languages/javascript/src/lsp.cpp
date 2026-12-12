// The javascript language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "javascript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      javascript::JavaScriptSharedServices>(
      argc, argv, "javascript-lsp", &javascript::register_lsp_services);
}
