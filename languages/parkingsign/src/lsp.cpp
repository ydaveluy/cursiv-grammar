// The parkingsign language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "parkingsign/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      parkingsign::ParkingsignSharedServices>(
      argc, argv, "parkingsign-lsp", &parkingsign::register_lsp_services);
}
