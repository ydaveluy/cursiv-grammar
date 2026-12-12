// The bencoding language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "bencoding/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      bencoding::BencodingSharedServices>(
      argc, argv, "bencoding-lsp", &bencoding::register_lsp_services);
}
