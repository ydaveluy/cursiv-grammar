// The memcachedprotocol language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "memcachedprotocol/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      memcachedprotocol::MemcachedProtocolSharedServices>(
      argc, argv, "memcachedprotocol-lsp",
      &memcachedprotocol::register_lsp_services);
}
