// The kquery language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "kquery/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      kquery::KquerySharedServices>(
      argc, argv, "kquery-lsp", &kquery::register_lsp_services);
}
