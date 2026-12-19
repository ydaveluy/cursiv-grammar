// The mps benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "mps/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<mps::MpsSharedServices,
                                    mps::register_lsp_services>(argc, argv);
}
