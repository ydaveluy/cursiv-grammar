// The swift language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "swift/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      swift::SwiftSharedServices>(
      argc, argv, "swift-lsp", &swift::register_lsp_services);
}
