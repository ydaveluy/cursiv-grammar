// The icon language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "icon/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      icon::IconSharedServices>(
      argc, argv, "icon-lsp", &icon::register_lsp_services);
}
