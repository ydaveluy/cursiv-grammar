// The turtledoc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "turtledoc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      turtledoc::TurtleDocSharedServices>(
      argc, argv, "turtledoc-lsp", &turtledoc::register_lsp_services);
}
