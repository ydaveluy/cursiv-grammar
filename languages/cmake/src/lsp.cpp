// The cmake language server. The editor starts it and talks to it
// over standard input and output.

#include "cmake/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<cmake::CmakeSharedServices>(
      argc, argv, "cmake-lsp", &cmake::register_lsp_services);
}
