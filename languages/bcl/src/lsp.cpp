// The bcl language server. The editor starts it and talks to it
// over standard input and output.

#include "bcl/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<bcl::BclSharedServices>(
      argc, argv, "bcl-lsp", &bcl::register_lsp_services);
}
