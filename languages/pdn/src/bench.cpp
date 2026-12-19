// The pdn benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "pdn/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<pdn::PdnSharedServices,
                                    pdn::register_lsp_services>(argc, argv);
}
