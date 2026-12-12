// The abnf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "abnf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      abnf::AbnfSharedServices>(
      argc, argv, "abnf-lsp", &abnf::register_lsp_services);
}
