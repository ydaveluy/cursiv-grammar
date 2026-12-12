// The calculator language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "calculator/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      calculator::CalculatorSharedServices>(
      argc, argv, "calculator-lsp", &calculator::register_lsp_services);
}
