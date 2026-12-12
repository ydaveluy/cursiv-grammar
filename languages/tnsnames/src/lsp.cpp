// The tnsnames language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "tnsnames/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      tnsnames::TnsnamesSharedServices>(
      argc, argv, "tnsnames-lsp", &tnsnames::register_lsp_services);
}
