// The plantuml language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "plantuml/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      plantuml::PlantUMLSharedServices>(
      argc, argv, "plantuml-lsp", &plantuml::register_lsp_services);
}
