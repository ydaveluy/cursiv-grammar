// The sysmlv2 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sysmlv2/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sysmlv2::SysmlV2SharedServices>(
      argc, argv, "sysmlv2-lsp", &sysmlv2::register_lsp_services);
}
