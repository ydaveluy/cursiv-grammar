// The janus language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "janus/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      janus::JanusSharedServices>(
      argc, argv, "janus-lsp", &janus::register_lsp_services);
}
