// The asn language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "asn/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      asn::AsnSharedServices>(
      argc, argv, "asn-lsp", &asn::register_lsp_services);
}
