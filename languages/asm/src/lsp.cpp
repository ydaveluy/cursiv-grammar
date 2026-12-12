// The nasm language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "nasm/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      nasm::NasmSharedServices>(
      argc, argv, "nasm-lsp", &nasm::register_lsp_services);
}
