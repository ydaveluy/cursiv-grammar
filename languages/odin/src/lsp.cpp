// The odin language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "odin/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      odin::OdinSharedServices>(
      argc, argv, "odin-lsp", &odin::register_lsp_services);
}
