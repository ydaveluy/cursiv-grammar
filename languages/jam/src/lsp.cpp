// The jam language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "jam/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      jam::JamSharedServices>(
      argc, argv, "jam-lsp", &jam::register_lsp_services);
}
