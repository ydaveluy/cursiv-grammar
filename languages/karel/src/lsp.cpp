// The karel language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "karel/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      karel::KarelSharedServices>(
      argc, argv, "karel-lsp", &karel::register_lsp_services);
}
