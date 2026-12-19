// The bdf benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "bdf/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<bdf::BdfSharedServices,
                                    bdf::register_lsp_services>(argc, argv);
}
