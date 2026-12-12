// The xsdregex language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "xsdregex/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      xsdregex::XsdRegexSharedServices>(
      argc, argv, "xsdregex-lsp", &xsdregex::register_lsp_services);
}
