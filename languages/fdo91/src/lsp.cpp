// The fdo91 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "fdo91/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      fdo91::Fdo91SharedServices>(
      argc, argv, "fdo91-lsp", &fdo91::register_lsp_services);
}
