// The codeql language server. The editor starts it and talks to it
// over standard input and output.

#include "codeql/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<codeql::CodeqlSharedServices>(
      argc, argv, "codeql-lsp", &codeql::register_lsp_services);
}
