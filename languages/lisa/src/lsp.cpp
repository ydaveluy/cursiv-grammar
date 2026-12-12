// The lisa language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lisa/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lisa::LisaSharedServices>(
      argc, argv, "lisa-lsp", &lisa::register_lsp_services);
}
