// The pest benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "pest/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<pest::PestSharedServices,
                                    pest::register_lsp_services>(argc, argv);
}
