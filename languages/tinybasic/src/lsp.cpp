// The tinybasic language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "tinybasic/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      tinybasic::TinybasicSharedServices>(
      argc, argv, "tinybasic-lsp", &tinybasic::register_lsp_services);
}
