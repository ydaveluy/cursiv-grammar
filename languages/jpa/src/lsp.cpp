// The jpa language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "jpa/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      jpa::JpaSharedServices>(
      argc, argv, "jpa-lsp", &jpa::register_lsp_services);
}
