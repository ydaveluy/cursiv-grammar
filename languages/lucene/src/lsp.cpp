// The lucene language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lucene/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lucene::LuceneSharedServices>(
      argc, argv, "lucene-lsp", &lucene::register_lsp_services);
}
