// The arithmetic language server. The editor starts it and talks to it
// over standard input and output.

#include "arithmetic/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<arithmetic::ArithmeticSharedServices>(
      argc, argv, "arithmetic-lsp", &arithmetic::register_lsp_services);
}
