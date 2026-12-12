// The infosapient language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "infosapient/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      infosapient::InfosapientSharedServices>(
      argc, argv, "infosapient-lsp", &infosapient::register_lsp_services);
}
