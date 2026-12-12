// The istc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "istc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      istc::IstcSharedServices>(
      argc, argv, "istc-lsp", &istc::register_lsp_services);
}
