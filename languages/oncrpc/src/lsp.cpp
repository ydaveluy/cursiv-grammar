// The oncrpc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "oncrpc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      oncrpc::OncrpcSharedServices>(
      argc, argv, "oncrpc-lsp", &oncrpc::register_lsp_services);
}
