// The databank language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "databank/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      databank::DatabankSharedServices>(
      argc, argv, "databank-lsp", &databank::register_lsp_services);
}
