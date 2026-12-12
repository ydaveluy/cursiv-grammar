// The turtle language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "turtle/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      turtle::TurtleSharedServices>(
      argc, argv, "turtle-lsp", &turtle::register_lsp_services);
}
