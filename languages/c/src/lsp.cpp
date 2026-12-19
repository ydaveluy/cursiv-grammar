// The c language server. The editor starts it and talks to it
// over standard input and output.

#include "c/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<c::CSharedServices>(
      argc, argv, "c-lsp", &c::register_lsp_services);
}
