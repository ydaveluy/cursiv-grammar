// The tinyc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "tinyc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      tinyc::TinycSharedServices>(
      argc, argv, "tinyc-lsp", &tinyc::register_lsp_services);
}
