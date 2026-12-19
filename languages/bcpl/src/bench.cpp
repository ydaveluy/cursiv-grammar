// The bcpl benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "bcpl/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<bcpl::BcplSharedServices,
                                    bcpl::register_lsp_services>(argc, argv);
}
