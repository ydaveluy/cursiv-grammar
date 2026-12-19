// The chip8 language server. The editor starts it and talks to it
// over standard input and output.

#include "chip8/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<chip8::Chip8SharedServices>(
      argc, argv, "chip8-lsp", &chip8::register_lsp_services);
}
