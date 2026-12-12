// The html language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "html/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      html::HtmlSharedServices>(
      argc, argv, "html-lsp", &html::register_lsp_services);
}
