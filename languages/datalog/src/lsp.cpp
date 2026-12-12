// The datalog language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "datalog/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      datalog::DatalogSharedServices>(
      argc, argv, "datalog-lsp", &datalog::register_lsp_services);
}
