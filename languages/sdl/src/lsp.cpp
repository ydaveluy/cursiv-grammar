// The sdl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sdl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sdl::SdlSharedServices>(
      argc, argv, "sdl-lsp", &sdl::register_lsp_services);
}
