// The mumps language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "mumps/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      mumps::MumpsSharedServices>(
      argc, argv, "mumps-lsp", &mumps::register_lsp_services);
}
