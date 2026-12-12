// The verilog language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "verilog/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      verilog::VerilogSharedServices>(
      argc, argv, "verilog-lsp", &verilog::register_lsp_services);
}
