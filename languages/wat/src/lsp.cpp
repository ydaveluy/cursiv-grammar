// The wat language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "wat/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      wat::WatSharedServices>(
      argc, argv, "wat-lsp", &wat::register_lsp_services);
}
