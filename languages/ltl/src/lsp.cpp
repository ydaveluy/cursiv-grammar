// The ltl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "ltl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      ltl::LtlSharedServices>(
      argc, argv, "ltl-lsp", &ltl::register_lsp_services);
}
