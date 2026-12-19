// The gff3 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "gff3/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<gff3::Gff3SharedServices,
                                    gff3::register_lsp_services>(argc, argv);
}
