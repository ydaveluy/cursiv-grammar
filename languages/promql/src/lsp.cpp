// The promql language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "promql/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      promql::PromqlSharedServices>(
      argc, argv, "promql-lsp", &promql::register_lsp_services);
}
