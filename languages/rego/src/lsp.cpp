// The rego language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rego/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rego::RegoSharedServices>(
      argc, argv, "rego-lsp", &rego::register_lsp_services);
}
