// The langium language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "langium/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      langium::LangiumSharedServices>(
      argc, argv, "langium-lsp", &langium::register_lsp_services);
}
