// The velocity language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "velocity/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      velocity::VelocitySharedServices>(
      argc, argv, "velocity-lsp", &velocity::register_lsp_services);
}
