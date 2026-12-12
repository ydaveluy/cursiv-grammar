// The zig language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "zig/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      zig::ZigSharedServices>(
      argc, argv, "zig-lsp", &zig::register_lsp_services);
}
