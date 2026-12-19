// The alef language server. The editor starts it and talks to it
// over standard input and output.

#include "alef/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<alef::AlefSharedServices>(
      argc, argv, "alef-lsp", &alef::register_lsp_services);
}
