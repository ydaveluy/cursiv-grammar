// The smalltalk language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "smalltalk/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      smalltalk::SmalltalkSharedServices>(
      argc, argv, "smalltalk-lsp", &smalltalk::register_lsp_services);
}
