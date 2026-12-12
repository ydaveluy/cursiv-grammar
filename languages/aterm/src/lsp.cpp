// The aterm language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "aterm/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      aterm::AtermSharedServices>(
      argc, argv, "aterm-lsp", &aterm::register_lsp_services);
}
