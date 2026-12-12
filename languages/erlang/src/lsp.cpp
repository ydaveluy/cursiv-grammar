// The erlang language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "erlang/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      erlang::ErlangSharedServices>(
      argc, argv, "erlang-lsp", &erlang::register_lsp_services);
}
