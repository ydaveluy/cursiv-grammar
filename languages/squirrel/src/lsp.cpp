// The squirrel language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "squirrel/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      squirrel::SquirrelSharedServices>(
      argc, argv, "squirrel-lsp", &squirrel::register_lsp_services);
}
