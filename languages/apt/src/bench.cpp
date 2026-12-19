// The apt benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "apt/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<apt::AptSharedServices,
                                    apt::register_lsp_services>(argc, argv);
}
