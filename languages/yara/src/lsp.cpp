// The yara language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "yara/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      yara::YaraSharedServices>(
      argc, argv, "yara-lsp", &yara::register_lsp_services);
}
