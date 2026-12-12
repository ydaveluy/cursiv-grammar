// The arithmetic language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "arithmetic/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      arithmetic::ArithmeticSharedServices>(
      argc, argv, "arithmetic-lsp", &arithmetic::register_lsp_services);
}
