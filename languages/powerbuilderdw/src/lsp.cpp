// The powerbuilderdw language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "powerbuilderdw/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      powerbuilderdw::PowerbuilderdwSharedServices>(
      argc, argv, "powerbuilderdw-lsp", &powerbuilderdw::register_lsp_services);
}
