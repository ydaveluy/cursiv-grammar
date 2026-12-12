// The idl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "idl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      idl::IdlSharedServices>(
      argc, argv, "idl-lsp", &idl::register_lsp_services);
}
