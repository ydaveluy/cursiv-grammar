// The geekcode language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "geekcode/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      geekcode::GeekcodeSharedServices>(
      argc, argv, "geekcode-lsp", &geekcode::register_lsp_services);
}
