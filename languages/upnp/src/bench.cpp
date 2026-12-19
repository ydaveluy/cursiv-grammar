// The upnp benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "upnp/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<upnp::UpnpSharedServices,
                                    upnp::register_lsp_services>(argc, argv);
}
