// The c language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "c/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      c::CSharedServices>(
      argc, argv, "c-lsp", &c::register_lsp_services);
}
