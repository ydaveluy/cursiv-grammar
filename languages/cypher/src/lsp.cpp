// The cypher language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "cypher/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      cypher::CypherSharedServices>(
      argc, argv, "cypher-lsp", &cypher::register_lsp_services);
}
