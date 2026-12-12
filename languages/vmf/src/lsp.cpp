// The vmf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "vmf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      vmf::VmfSharedServices>(
      argc, argv, "vmf-lsp", &vmf::register_lsp_services);
}
