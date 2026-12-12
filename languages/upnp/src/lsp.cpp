// The upnp language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "upnp/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      upnp::UpnpSharedServices>(
      argc, argv, "upnp-lsp", &upnp::register_lsp_services);
}
