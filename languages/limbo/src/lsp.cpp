// The limbo language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "limbo/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      limbo::LimboSharedServices>(
      argc, argv, "limbo-lsp", &limbo::register_lsp_services);
}
