// The dcm language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "dcm/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      dcm::DcmSharedServices>(
      argc, argv, "dcm-lsp", &dcm::register_lsp_services);
}
