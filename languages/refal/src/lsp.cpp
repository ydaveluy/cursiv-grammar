// The refal language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "refal/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      refal::RefalSharedServices>(
      argc, argv, "refal-lsp", &refal::register_lsp_services);
}
