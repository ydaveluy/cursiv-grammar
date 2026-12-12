// The hypertalk language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "hypertalk/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      hypertalk::HypertalkSharedServices>(
      argc, argv, "hypertalk-lsp", &hypertalk::register_lsp_services);
}
