// The xpath language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "xpath/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      xpath::XpathSharedServices>(
      argc, argv, "xpath-lsp", &xpath::register_lsp_services);
}
