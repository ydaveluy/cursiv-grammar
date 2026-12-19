// The bdf language server. The editor starts it and talks to it
// over standard input and output.

#include "bdf/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<bdf::BdfSharedServices>(
      argc, argv, "bdf-lsp", &bdf::register_lsp_services);
}
