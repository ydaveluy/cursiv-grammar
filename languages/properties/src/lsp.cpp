// The properties language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "properties/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      properties::PropertiesSharedServices>(
      argc, argv, "properties-lsp", &properties::register_lsp_services);
}
