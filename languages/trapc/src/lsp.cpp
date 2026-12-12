// The trapc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "trapc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      trapc::TrapcSharedServices>(
      argc, argv, "trapc-lsp", &trapc::register_lsp_services);
}
