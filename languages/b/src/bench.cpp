// The b benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "b/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<b::BSharedServices,
                                    b::register_lsp_services>(argc, argv);
}
