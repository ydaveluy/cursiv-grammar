// The xquery language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "xquery/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      xquery::XQuerySharedServices>(
      argc, argv, "xquery-lsp", &xquery::register_lsp_services);
}
