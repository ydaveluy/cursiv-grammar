// The gml language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "gml/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      gml::GmlSharedServices>(
      argc, argv, "gml-lsp", &gml::register_lsp_services);
}
