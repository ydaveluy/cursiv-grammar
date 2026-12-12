// The swiftfin language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "swiftfin/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      swiftfin::SwiftFinSharedServices>(
      argc, argv, "swiftfin-lsp", &swiftfin::register_lsp_services);
}
