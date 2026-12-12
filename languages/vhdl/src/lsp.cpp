// The vhdl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "vhdl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      vhdl::VhdlSharedServices>(
      argc, argv, "vhdl-lsp", &vhdl::register_lsp_services);
}
