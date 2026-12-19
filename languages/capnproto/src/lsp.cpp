// The capnproto language server. The editor starts it and talks to it
// over standard input and output.

#include "capnproto/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<capnproto::CapnprotoSharedServices>(
      argc, argv, "capnproto-lsp", &capnproto::register_lsp_services);
}
